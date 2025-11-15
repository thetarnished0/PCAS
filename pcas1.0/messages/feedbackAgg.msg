import veins.modules.messages.BaseFrame1609_4;

namespace veins;

packet PCASFeedbackAgg extends BaseFrame1609_4 {
    bool verifyResult;         
    double aggOverHead;         
    double aggverifyOverHead;        
    double totalDelay;         
    LAddress::L2Type asId;  
    LAddress::L2Type targetRsuId; 
}