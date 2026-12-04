#ifndef _RP2_ELF_MACHDEP_H_
#define _RP2_ELF_MACHDEP_H_

#define ELF_MACHDEP_ID_CASES                                            \
                case EM_ARM:                                            \
                        break;

#define ARCH_ELFSIZE            32      /* MD native binary size */
#define EM_NATIVE               EM_ARM

/* ARM relocations (subset used by 32-bit ARM ELF). */
#define R_ARM_NONE              0
#define R_ARM_PC24              1
#define R_ARM_ABS32             2
#define R_ARM_REL32             3
#define R_ARM_CALL              28
#define R_ARM_JUMP24            29
#define R_ARM_TARGET1           38
#define R_ARM_V4BX              40
#define R_ARM_PREL31            42
#define R_ARM_MOVW_ABS_NC       43
#define R_ARM_MOVT_ABS          44
#define R_TYPE(name)            __CONCAT(R_ARM_,name)

#endif
