#include "Endiantest.h"
#include "Endian.h"
#include <iostream>
using namespace std;

void test_end()
{
    uint16_t u16 = 0xff11;
    uint32_t u32 = 0xff11ff11;
    uint64_t u64 = 0xff11ff11ff11ff11;

    {
        using namespace muduo::net::sockets;
        
        cout << "host----network" <<endl;
        cout << hex << hostToNetwork16(u16) <<endl; // 11ff
        cout << hex << hostToNetwork32(u32) <<endl; // 11ff11ff
        cout << hex << hostToNetwork64(u64) <<endl; // 11ff11ff11ff11ff

        cout << "network---host" <<endl;
        cout << hex << networkToHost16(u16) <<endl; 
        cout << hex << networkToHost32(u32) <<endl;
        cout << hex << networkToHost64(u64) <<endl;
    }
}