#pragma once
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"
#include "veins/modules/messages/signAgg_m.h"
#include "veins/modules/messages/feedbackAgg_m.h"
#include "veins/modules/application/traci/PCASECC.h"
#include <chrono>

namespace veins {
class VEINS_API PCASASApp : public DemoBaseApplLayer {
public:
    ~PCASASApp() override;
    void initialize(int stage) override;

protected:
	void onSignAgg(PCASAggSign* SignA) override;  //# 接收车辆消息
private:
    PCASECC ecc;                //# ECC工具类
    string asId;               
	
		int n;//聚合数目
		//需要解析出来的变量
		ECn Y;
		Big w;
		vector<PCASKeyPair> kp_v;
		vector<PCASPseudonym> pseu_v;
		vector<string> msg_v;
		vector<ECn> Y1i_v;

    // 辅助方法
    //void initPCAS();            //# 初始化ECC
    void sendFeedbackAgg(LAddress::L2Type targetRsuId, bool verifyResult, double aggDelay, double verifyDelay, double totalDelay); //生成聚合签名并发送给AS
	void parseRSU(PCASAggSign* SignA);//解析消息参数
};
}