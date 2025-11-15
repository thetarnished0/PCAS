#pragma once
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"
#include "veins/modules/messages/signS_m.h"
#include "veins/modules/messages/feedbackS_m.h"
#include "veins/modules/application/traci/PCASECC.h"
#include <chrono>

namespace veins {
class VEINS_API PCASRSUApp : public DemoBaseApplLayer {
public:
    ~PCASRSUApp() override;
    void initialize(int stage) override;

protected:
	void onSignS(PCASObuMsg* SignS) override;  //# 接收车辆消息
	//void handleLowerMsg(cMessage* msg) override;
private:
    PCASECC ecc;                //# ECC工具类
    string rsuId;               //# RSU ID（简化："RSU_001"）

    // 辅助方法
    void initPCAS();            //# 初始化ECC
    void sendFeedback(LAddress::L2Type targetObuId, bool verifyResult, double signDelay, double verifyDelay, double totalDelay);
};
}
