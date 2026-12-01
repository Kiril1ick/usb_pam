#define PAM_SM_AUTH
#include <security/pam_modules.h>
#include <security/pam_ext.h>
#include <pwd.h>
#include <stdlib.h>
#include <syslog.h>

#include "device.h"
#include "list.h"
#include "config.h"
#include "./crypto/crypt.h"

PAM_EXTERN int pam_sm_authenticate(pam_handle_t *pamh, int flags, int argc, const char **argv) {
    const char *username = NULL;
    
    // 1. Получаем имя пользователя, который пытается войти
    if (pam_get_user(pamh, &username, NULL) != PAM_SUCCESS || username == NULL) {
        return PAM_AUTH_ERR;
    }

    // 2. Узнаем UID пользователя по его имени
    struct passwd *pw = getpwnam(username);
    if (pw == NULL) {
        return PAM_USER_UNKNOWN;
    }
    unsigned target_uid = (unsigned)pw->pw_uid;

    // 3. Ищем путь к личному конфигу в /etc/usb_pam.cfg
    char *cfg_path = get_user_config(target_uid);
    if (cfg_path == NULL) {
        pam_syslog(pamh, LOG_NOTICE, "Конфигурация USB для %s не найдена", username);
        return PAM_IGNORE; // Пропускаем дальше (например, к вводу обычного пароля)
    }

    // 4. Загружаем белый список хешей из usr.config
    node *allowed_list = read_config_from_list(cfg_path);
    free(cfg_path);
    if (allowed_list == NULL) {
        return PAM_AUTH_ERR;
    }

    // 5. Сканируем подключенные сейчас USB-устройства и считаем их хеши
    hash_alg alg = { .halg = STRIBOG, .hsize = KEY256 };
    node *current_list = init_devices_list();
    if (current_list == NULL) {
        clear_devices_list(allowed_list);
        return PAM_AUTH_ERR;
    }
    hashing_gevices_id(current_list, &alg);

    // 6. Строгая проверка: ВСЕ устройства из белого списка (allowed_list) должны присутствовать в current_list
    int auth_status = PAM_SUCCESS; // Изначально считаем, что проверка пройдена
    node *req_dev = allowed_list;

    // Проходим по каждому требуемому устройству из конфигурационного файла
    while (req_dev != NULL) {
        if (req_dev->device != NULL) {
            // Ищем требуемое устройство из конфига в списке физически подключенных прямо сейчас
            if (search_in_list(current_list, req_dev->device) == NULL) {
                // Если хотя бы ОДНО устройство из конфига не подключено — сразу блокируем доступ!
                auth_status = PAM_AUTH_ERR;
                pam_syslog(pamh, LOG_WARNING, "Отсутствует обязательное USB-устройство (Хеш: %.16s...)", req_dev->device->hash);
                break; 
            }
        }
        req_dev = req_dev->next;
    }

    if (auth_status == PAM_SUCCESS) {
        pam_syslog(pamh, LOG_INFO, "Все обязательные USB-устройства подключены. Доступ для %s разрешен.", username);
    }


    // 7. Очищаем всю динамическую память
    clear_devices_list(current_list);
    clear_devices_list(allowed_list);

    return auth_status;
}

// Заглушка для управления учетными данными (обязательна по стандарту PAM)
PAM_EXTERN int pam_sm_setcred(pam_handle_t *pamh, int flags, int argc, const char **argv) {
    return PAM_SUCCESS;
}
