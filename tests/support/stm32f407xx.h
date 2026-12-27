// Host stand-in for the CMSIS device header, so firmware sources that include
// it can compile on the host. Intentionally empty: code under test that
// touches registers belongs on the target, not in host tests. If something
// here starts needing register definitions, that's a sign it should go
// through a HAL function that a fake can replace.
#ifndef VARIO_TESTS_STM32F407XX_STUB_H
#define VARIO_TESTS_STM32F407XX_STUB_H
#endif
