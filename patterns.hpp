#pragma once

// Rows 0..13 are voices, 14 is accent and 15 is flam. Bit 0 plays first.
inline unsigned factoryRow(unsigned bank, unsigned row) {
  constexpr unsigned grooves[][3] = {{0x1141, 0x1010, 0x5555},
                                     {0x4109, 0x1090, 0x2222},
                                     {0x8421, 0x2040, 0xaaaa},
                                     {0x1001, 0x5500, 0x1111},
                                     {0x1101, 0xf510, 0x5555}};
  if (bank >= 5)
    return 0;
  switch (row) {
  case 0:
    return grooves[bank][0] * 65537u;
  case 1:
    return grooves[bank][1] * 65537u;
  case 3:
    return bank >= 3 ? 0x4a000000u : 0;
  case 7:
    return bank == 1 ? 0x24822482u : 0;
  case 11:
    return grooves[bank][2] * 65537u;
  case 12:
    return 0x80008000u;
  case 14:
    return 0x11111111u;
  default:
    return 0;
  }
}
