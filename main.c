#include "stdio.h"
#include <stdint.h>
#include "cpu.h"
#include "bus.h"
#include "cartridge.h"

extern struct CPU cpu;


int main(void) {

    if(load_cartridge("dmg-acid2.gb")) {
        return 1;
    }
    if (!is_cartridge_supported()){
        return 1;
    }
    if (!is_header_checksum_valid()){
        return 1;
    }
    cpu_init(get_header_checksum());
    
    //execute();

    return 0;
}
