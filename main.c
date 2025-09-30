#include <stdint.h>
#include "tm4c123gh6pm.h"
#define NVIC_IPR7_R            (*((volatile uint32_t *)0xE000E41C))
#define NVIC_ISER0_R           (*((volatile uint32_t *)0xE000E100))
#define SYST_CVR               (*((volatile uint32_t *)0xE000E018))
#define SYST_RVR               (*((volatile uint32_t *)0xE000E014))
#define SYST_CSR               (*((volatile uint32_t *)0xE000E010))
#define LED_RED     0x02  // PF1
#define LED_BLUE    0x04  // PF2
#define LED_GREEN   0x08  // PF3
#define LED_MASK    (LED_RED | LED_BLUE | LED_GREEN)
#define SW1_MASK    0x10  // PF4
#define SW2_MASK    0x01  // PF0
#define SW_MASK     (SW1_MASK | SW2_MASK)
#define LED_MASK_PCTL 0x0000FFF0UL
#define SW_MASK_PCTL  0x000F000FUL
void portf_init(void);
void GPIOF_Handler(void);
void SysTickHandler(void);
void portf_init(void) {
    volatile unsigned long delay;
    SYSCTL_RCGC2_R |= 0x00000020;
    delay = SYSCTL_RCGC2_R;
    GPIO_PORTF_LOCK_R = 0x4C4F434B; 
    GPIO_PORTF_CR_R = SW2_MASK; 
    GPIO_PORTF_LOCK_R = 0; 
    GPIO_PORTF_AFSEL_R &= ~LED_MASK;
    GPIO_PORTF_PCTL_R  &= ~LED_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~LED_MASK;
    GPIO_PORTF_DIR_R   |= LED_MASK; 
    GPIO_PORTF_DEN_R   |= LED_MASK;
    GPIO_PORTF_AFSEL_R &= ~SW_MASK;
    GPIO_PORTF_PCTL_R  &= ~SW_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~SW_MASK;
    GPIO_PORTF_DIR_R   &= ~SW_MASK; 
    GPIO_PORTF_PUR_R   |= SW_MASK; 
    GPIO_PORTF_DEN_R   |= SW_MASK;
    GPIO_PORTF_IM_R  &= ~SW_MASK;  
    GPIO_PORTF_IS_R  &= ~SW2_MASK; 
    GPIO_PORTF_IBE_R &= ~SW2_MASK; 
    GPIO_PORTF_IEV_R &= ~SW2_MASK; 
    GPIO_PORTF_ICR_R = SW2_MASK;
    GPIO_PORTF_IM_R |= SW2_MASK; 
    NVIC_IPR7_R = (NVIC_IPR7_R & 0xF0FFFFFF) | (3 << 21);
    NVIC_ISER0_R |= 1 << 30; 
}
void GPIOF_Handler(void) {

    if (GPIO_PORTF_MIS_R & SW2_MASK) {
        GPIO_PORTF_DATA_R ^= LED_BLUE;
        GPIO_PORTF_ICR_R = SW2_MASK; 
    }
}
void SysTickHandler(void) {
    GPIO_PORTF_DATA_R ^= LED_RED; 
}
int main(void) {
    portf_init();
    SYST_CVR = 0;
    SYST_RVR = 16000 * 500; 
    SYST_CSR = 7; 
    __asm("    CPSIE   I");
    while (1) {
    }
}
