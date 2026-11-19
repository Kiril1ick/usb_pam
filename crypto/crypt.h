#pragma once
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "./stribog/gost_3411_2012_calc.h"
#include "./sha2/sha2.h"
#include "../list.h"
#include "../device.h"


typedef enum {STRIBOG = 1, SHA2 = 2} hash_func;
typedef enum  {KEY512 = 512, KEY256 = 256} hash_size;

typedef struct hash_alg_t{
    hash_func halg;
    hash_size hsize;
}hash_alg;

hash_alg str_to_enum (char * str);

char * enum_to_str(hash_alg * hash_alg);


char * get_hash(char * data, hash_alg * hash_alg);