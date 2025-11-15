#pragma once
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"
#include "veins/modules/messages/signS_m.h"
#include "veins/modules/messages/feedbackS_m.h"
#include "veins/modules/application/traci/PCASECC.h"
#include <chrono>

namespace veins {
class VEINS_API PCASOBUApp : public DemoBaseApplLayer {
public:
    ~PCASOBUApp() override;
    void initialize(int stage) override;

protected:
	void handleSelfMsg(cMessage* msg) override;
    void onFeedBS(PCASFeedbackMsg* FBS) override;  //接收RSU反馈
    //void handleLowerMsg(cMessage* msg) override;

private:
    // PCAS核心组件
    PCASECC ecc;                //ECC
    PCASPseudonym pseu;         //车辆伪名
    PCASKeyPair keyPair;        //车辆密钥对
    string rid;                 //车辆真实ID（简化："OBU_001"）
	cMessage* sendSignS;

    // 仿真参数
    int sendInterval = 200;     //消息发送间隔（ms，符合DSRC 100-300ms）
    double lastSignDelay = 0;    //上一次签名延迟

    void initPCAS();            //初始化PCAS（伪名、密钥）
    void sendSignedMsg();       //生成签名并发送给RSU
    string generateMsgContent();//生成消息内容（速度、位置）
};
}
