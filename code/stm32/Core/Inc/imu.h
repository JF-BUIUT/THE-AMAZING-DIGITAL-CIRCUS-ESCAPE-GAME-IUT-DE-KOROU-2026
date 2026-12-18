/* imu.h — accéléromètre ISM330DHCX de la carte (I2C) : angle d'inclinaison de la boîte. */
#ifndef IMU_H
#define IMU_H

int  imu_init(void);                  /* 1 si le capteur est trouvé */
int  imu_tilt_deg(int *deg);          /* 1 si lecture réussie : angle en degrés (-180..180) */
void imu_raw(int *ax, int *ay, int *az);   /* dernière lecture brute (pour le test) */

#endif
