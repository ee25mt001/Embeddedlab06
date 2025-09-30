#include <stdint.h>
#include "tm4c123gh6pm.h"

// --- Manual Register Definitions (To ensure compilation without project include path setup) ---
#define NVIC_IPR7_R            (*((volatile uint32_t *)0xE000E41C))
#define NVIC_ISER0_R           (*((volatile uint32_t *)0xE000E100))
#define SYST_CVR               (*((volatile uint32_t *)0xE000E018))
#define SYST_RVR               (*((volatile uint32_t *)0xE000E014))
#define SYST_CSR               (*((volatile uint32_t *)0xE000E010))

// -------------------- LED and Switch bit masks --------------------
#define LED_RED     0x02  // PF1
#define LED_BLUE    0x04  // PF2
#define LED_GREEN   0x08  // PF3
#define LED_MASK    (LED_RED | LED_BLUE | LED_GREEN)

#define SW1_MASK    0x10  // PF4
#define SW2_MASK    0x01  // PF0
#define SW_MASK     (SW1_MASK | SW2_MASK)

// -------------------- Port Control masks --------------------
#define LED_MASK_PCTL 0x0000FFF0UL
#define SW_MASK_PCTL  0x000F000FUL

// ====================================================================
// Function Declarations
// ====================================================================
void portf_init(void);
void GPIOF_Handler(void);
void SysTickHandler(void);

// ====================================================================
// Port F Initialization
// ====================================================================
void portf_init(void) {
    volatile unsigned long delay;
    // Enable clock for Port F (0x00000020)
    SYSCTL_RCGC2_R |= 0x00000020;
    delay = SYSCTL_RCGC2_R;

    // --- Unlock PF0 (needed for SW2) ---
    GPIO_PORTF_LOCK_R = 0x4C4F434B; // Magic unlock value
    GPIO_PORTF_CR_R = SW2_MASK; // Allow changes on PF0
    GPIO_PORTF_LOCK_R = 0; // Re-lock

    // --- LED setup (PF1-3) ---
    GPIO_PORTF_AFSEL_R &= ~LED_MASK;
    GPIO_PORTF_PCTL_R  &= ~LED_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~LED_MASK;
    GPIO_PORTF_DIR_R   |= LED_MASK; // Output
    GPIO_PORTF_DEN_R   |= LED_MASK;

    // --- Switch setup (PF0, PF4) ---
    GPIO_PORTF_AFSEL_R &= ~SW_MASK;
    GPIO_PORTF_PCTL_R  &= ~SW_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~SW_MASK;
    GPIO_PORTF_DIR_R   &= ~SW_MASK; // Input
    GPIO_PORTF_PUR_R   |= SW_MASK; // Enable pull-up
    GPIO_PORTF_DEN_R   |= SW_MASK;

    // --- Interrupt setup for SW2 (PF0) ---
    GPIO_PORTF_IM_R  &= ~SW_MASK;  // Mask all Port F interrupts during setup
    GPIO_PORTF_IS_R  &= ~SW2_MASK; // Edge sensitive for SW2

    // Falling edge configuration for SW2 (PF0)
    GPIO_PORTF_IBE_R &= ~SW2_MASK; // Single edge controlled by IEV
    GPIO_PORTF_IEV_R &= ~SW2_MASK; // Falling edge trigger

    // Clear and Unmask interrupts for SW2
    GPIO_PORTF_ICR_R = SW2_MASK;
    GPIO_PORTF_IM_R |= SW2_MASK; // Only unmask SW2 (PF0)

    // --- NVIC setup for Port F interrupt (IRQ 30) ---
    NVIC_IPR7_R = (NVIC_IPR7_R & 0xF0FFFFFF) | (3 << 21);
    NVIC_ISER0_R |= 1 << 30; // Enable interrupt 30
}

// ====================================================================
// GPIOF Interrupt Handler
// ====================================================================
void GPIOF_Handler(void) {
    // Check if SW2 (PF0) caused the interrupt
    if (GPIO_PORTF_MIS_R & SW2_MASK) {
        GPIO_PORTF_DATA_R ^= LED_BLUE; // Toggle BLUE LED
        GPIO_PORTF_ICR_R = SW2_MASK;   // Clear SW2 interrupt flag
    }
    // We ignore SW1, but if it were used, its flag would be cleared here too.
}

// ====================================================================
// SysTick Handler
// ====================================================================
void SysTickHandler(void) {
    GPIO_PORTF_DATA_R ^= LED_RED; // Toggle RED LED
}

// ====================================================================
// Main Function
// ====================================================================
int main(void) {
    portf_init();

    // SysTick setup: toggle every ~0.5s with a 16 MHz clock
    SYST_CVR = 0;
    SYST_RVR = 16000 * 500; // Reload value for ~500ms at 16MHz
    SYST_CSR = 7; // Enable SysTick, interrupt, and system clock

    // Enable global interrupts
    __asm("    CPSIE   I");

    while (1) {
        // Main loop is empty, all work is done by interrupts
    }
}
