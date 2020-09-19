
#include <stdint.h>
#include <stdbool.h>


/// read, modify, write a register, shifted
#define RDMDWR_SHL_F(reg, shft, and, or) (reg) = ((reg) & ~((and) << (shft)) | ((or) << (shft)))

/// read, modify, write a register
#define RDMDWR_F(reg, and, or) (reg) = ((reg) & ~(and) | (or))


/// dimension of static arrays
#define DIM_OF_F(a) (sizeof(a)/sizeof(*a))


#ifdef __cplusplus
// little -> big endian
inline uint_least16_t le2be_f(int_least16_t v) { return __REV16(v); }
inline uint_least16_t le2be_f(uint_least16_t v) { return __REV16(v); }
// little -> big endian
inline uint_least32_t le2be_f(uint_least32_t v) { return __REV(v); }
#endif
