#pragma once
class Workstation
{
protected:
    bool occupied;
public:

    Workstation();//构造函数进行初始化
    
    bool isOccupied()const;//查询工位状态

    void occupy();//占用工位
    void release();//释放工位

};
