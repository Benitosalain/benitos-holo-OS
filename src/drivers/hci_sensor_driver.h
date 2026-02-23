#ifndef HCI_SENSOR_DRIVER_H
#define HCI_SENSOR_DRIVER_H

int hci_sensor_init();
int hci_sensor_ioctl(int cmd, void* arg);
void hci_sensor_driver_entry();

#endif // HCI_SENSOR_DRIVER_H
