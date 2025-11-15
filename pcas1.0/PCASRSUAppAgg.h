#pragma once
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"
#include "veins/modules/messages/signAgg_m.h"
#include "veins/modules/messages/feedbackAgg_m.h"
#include "veins/modules/application/traci/PCASECC.h"
#include <chrono>

namespace veins {
class VEINS_API PCASRSUAppAgg : public DemoBaseApplLayer {
public:
    ~PCASRSUAppAgg() override;
    void initialize(int stage) override;

protected:
	void onSignS(PCASObuMsg* SignS) override;  //# 接收车辆消息
	void onFeedBA(PCASFeedbackAgg* FBA) override;//接受AS的反馈
	//void handleLowerMsg(cMessage* msg) override;
private:
    PCASECC ecc;                //# ECC工具类
    string rsuId;               //# RSU ID（简化："RSU_001"）

		int n;//聚合5条消息
		int num;//当前已接收到的消息个数
		//签名变量存储
		vector<PCASKeyPair> kp_v;
		vector<PCASPseudonym> pseu_v;
		vector<string> msg_v;
		vector<int> timestamp_v;
		vector<PCASSignature> sign_v;
		//相应的字符串形式便于传输
		string kp_s;
		string pseu_s;
		string msg_s;
		string timestamp_s;
		string Y_s;
		string w_s;


    // 辅助方法
    //void initPCAS();            //# 初始化ECC
    void sendSignedMsgAgg(PCASSignature& aggResult,double aggDelay); //生成聚合签名并发送给AS
	void parseV(PCASObuMsg* obuMsg);//解析消息参数
    //string generateMsgContent();//生成消息内容
};
}