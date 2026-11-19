#include "crypt.h"

#define DEFAULT_HASH_SIZE 512

TGOSTHashContext *CTX;

static void HashPrint(TGOSTHashContext *CTX)
{
    printf("%d bit hash sum: \n", CTX->hash_size);
    int i;
    if (CTX->hash_size == 256)
        for(i = 32; i < 64; i++)
            printf("%02x", CTX->hash[i]);
    else
        for(i = 0; i < 64; i++)
            printf("%02x", CTX->hash[i]);
    printf("\n");
}

char * GetHashString_stribog(const char *str, int hash_size)
{
    uint8_t *buffer;
    TGOSTHashContext ctx;
    buffer = malloc(strlen(str));
    memcpy(buffer, str, strlen(str));
    GOSTHashInit(&ctx, hash_size);
    GOSTHashUpdate(&ctx, buffer, strlen(str));
    GOSTHashFinal(&ctx);
    //printf("GOST 34.11-2012 \"Stribog\"\nString: %s\n", str);
    //HashPrint(&ctx);
    free(buffer);
    int bytes_to_print = (hash_size == 256) ? 32 : 64;
    int start_index = (hash_size == 256) ? 32 : 0;

    // Выделяем память в куче под строку: по 2 символа на байт + 1 байт под ноль-терминатор '\0'
    char *hex_result = malloc((bytes_to_print * 2) + 1);
    if (hex_result == NULL) return NULL;

    // Заполняем текстовый буфер шестнадцатеричными символами
    for (int i = 0; i < bytes_to_print; i++) {
        sprintf(&hex_result[i * 2], "%02x", ctx.hash[start_index + i]);
    }
    hex_result[bytes_to_print * 2] = '\0';

    return hex_result;
}

char * GetHashString_sha2(const char *str, int hash_size)
{
    uint8_t * result = calloc(129, 1);
    sha512_ctx ctx;
    sha256_ctx ctx2;
    uint8_t * digest = calloc(129, 1);
    if(hash_size == 256){
        sha256_init(&ctx2);
        sha256_update(&ctx2, str, strlen(str));
        sha256_final(&ctx2, digest);
        for (int i = 0; i < 32; i++) {
            sprintf(result + (i * 2), "%02x", digest[i]);
        }
        free(digest);
        return result;
    }
    else if(hash_size == 512){
        sha512_init(&ctx);
        sha512_update(&ctx, str, strlen(str));
        sha512_final(&ctx, digest);
        for (int i = 0; i < 64; i++) {
            sprintf(result + (i * 2), "%02x", digest[i]);
        }
        free(digest);
        return result;
    }
    return NULL;
}


char * get_hash(char * data, hash_alg * hash_alg){
    char * hash = NULL;
    if(hash_alg->halg == 1){
        if(hash_alg->hsize == 512 || hash_alg->hsize == 256){
            hash = GetHashString_stribog(data, hash_alg->hsize);
        }
        else
            return NULL;
    }
    else if(hash_alg->halg == 2){
        if(hash_alg->hsize == 512 || hash_alg->hsize == 256){
            hash = GetHashString_sha2(data, hash_alg->hsize);
        }
        else
            return NULL;
    }
    return hash;
};

char * enum_to_str(hash_alg * hash_alg){
    char * alg_and_len = calloc(17, 1);

    switch (hash_alg->halg)
    {
    case 1:
        strcat(alg_and_len, "STRIBOG:");
        break;
    case 2:
        strcat(alg_and_len, "SHA2:");
        break;
    default:
        free(alg_and_len);
        return 0;
    }

    switch (hash_alg->hsize)
    {
    case 256:
        strcat(alg_and_len,"KEY256");
        break;
    case 512:
        strcat(alg_and_len,"KEY512");
        break;
    default:
        free(alg_and_len);
        return 0;
    }
    return alg_and_len;
}


hash_alg str_to_enum (char * str){
    hash_alg hash_alg;
    char alg[10];
    char size[7];
    int parsed = sscanf(str, "%9[^:]:%6s", alg, size);

    if(strcmp(alg,"STRIBOG") == 0) hash_alg.halg = STRIBOG;
    else if (strcmp(alg,"SHA2") == 0) hash_alg.halg = SHA2;

    if(strcmp(size,"KEY256") == 0) hash_alg.hsize = KEY256;
    else if (strcmp(size,"KEY512") == 0) hash_alg.hsize = KEY512;
    return hash_alg;
}