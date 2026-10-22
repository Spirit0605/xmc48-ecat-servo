#ifndef USB_DEBUG_H
#define USB_DEBUG_H

void USB_Debug_Tick1ms(void); /* Called only by the system timer ISR. */
void USB_Debug_Task(void);   /* Bounded foreground RX/TX and command dispatch. */

#endif
