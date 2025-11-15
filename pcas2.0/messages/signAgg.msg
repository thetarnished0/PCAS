import veins.base.utils.Coord;
import veins.modules.messages.BaseFrame1609_4;
import veins.base.utils.SimpleAddress;

namespace veins;

packet PCASAggSign extends BaseFrame1609_4 {
	string aggY;
	string aggW;
	
	string pseuA;//$分隔
	string kpA;
	string mA;
	string tA;
	string YA;
	string wA;
	
	double aggOverHead;          
    LAddress::L2Type senderId; 
}