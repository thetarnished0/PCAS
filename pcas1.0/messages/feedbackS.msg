import veins.modules.messages.BaseFrame1609_4;

namespace veins;

packet PCASFeedbackMsg extends BaseFrame1609_4 {
    bool verifyResult;         
    double signDelay;         
    double verifyDelay;        
    double totalDelay;         
    LAddress::L2Type rsuId;  
    LAddress::L2Type targetObuId; 
}