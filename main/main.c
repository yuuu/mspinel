#include <stdio.h>
#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rpspinel_vm.h"
#if LIB_PICO_STDIO_USB
#include "pico/stdio_usb.h"
#include "tusb.h"
#endif

/* The main program, VM 0 (the spinel component keeps the table of VMs,
   vms.c). */
#define MAIN_VM_STACK_SIZE (32 * 1024)
#define MAIN_VM_PRIORITY   5

/* With USB the console appears on the computer only once the chip runs and
   a terminal opens it, and what was printed before is lost. So a chip that
   finds a computer gives the terminal (rake monitor) a moment; one powered
   from a charger or a battery starts at once. */
#define USB_HOST_MS     800
#define USB_TERMINAL_MS 3000

static void wait_for_terminal(void) {
#if LIB_PICO_STDIO_USB
  for (int ms = 0; ms < USB_TERMINAL_MS && !stdio_usb_connected(); ms += 10) {
    if (ms >= USB_HOST_MS && !tud_mounted()) return;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
#endif
}

static void start(void *arg) {
  (void)arg;
  /* here and not in main: the USB interrupts take the core they are set up
     on, and the scheduler runs by now */
  stdio_init_all();
  wait_for_terminal();
  if (rpspinel_task_init() != 0) panic("no memory for the table of VMs");
  /* the others start when a program asks (Task.new) */
  if (rpspinel_task_start(0, -1, MAIN_VM_PRIORITY, MAIN_VM_STACK_SIZE) != 0) panic("could not start the main VM");
  vTaskDelete(NULL);
}

int main(void) {
  xTaskCreateAffinitySet(start, "start", 1024, NULL, MAIN_VM_PRIORITY, 1u << 0, NULL);
  vTaskStartScheduler();
  panic("the scheduler did not start");
}
