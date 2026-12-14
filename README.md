# Car-Black-Box
an event data recorder for a vehicle on a PIC16F877A. It shows the time, the latest event (gear shift or collision) and the speed on a 16x2 CLCD. Each event is saved with its timestamp to an external EEPROM, which keeps the last 10 logs. A password-protected menu lets the user view, download and clear the logs, change the password and set the time.
