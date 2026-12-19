#include "Workstation.h"

Workstation:: Workstation()//构造函数进行初始化
{
    occupied = false;
}
bool Workstation:: isOccupied()const//查询工位状态
{
    return occupied;
}
void Workstation:: occupy()//占用工位
{
    occupied = true;
}
void Workstation:: release()//释放工位
{
    occupied = false;
}