#ifndef AMBIENT_SENSOR_DRIVER_H
#define AMBIENT_SENSOR_DRIVER_H

int ambient_sensor_init();
int ambient_sensor_ioctl(int cmd, void* arg);
void ambient_sensor_driver_entry();

#endif // AMBIENT_SENSOR_DRIVER_H
