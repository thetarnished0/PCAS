import veins.base.utils.SimpleAddress;  //地址类型
import veins.modules.messages.BaseFrame1609_4;  //继承IEEE 802.11p基础帧
import veins.base.utils.Coord;  //坐标（车辆位置）

namespace veins;

packet PCASObuMsg extends BaseFrame1609_4 {
    string pseu;               
    string pk;                 
    string sigY1;             
    string sigW;                  
    string msgContent;         
    int timestamp;             
	double signDelay;          
    LAddress::L2Type senderId; 
}