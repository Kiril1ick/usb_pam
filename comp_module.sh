# 1. Компиляция библиотеки PAM
gcc -fPIC -shared pam_usb.c list.c device.c config.c ./crypto/crypt.c ./crypto/stribog/gost_3411_2012_calc.c ./crypto/sha2/sha2.c -lpam -o pam_usb.so


# 2. Копирование в системный каталог PAM
# Для Ubuntu / Debian / Astra Linux:
sudo mkdir -p /usr/lib/security/
sudo cp pam_usb.so /usr/lib/security/
sudo chmod 644 /usr/lib/security/pam_usb.so