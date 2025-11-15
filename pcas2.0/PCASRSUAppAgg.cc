#include "PCASRSUAppAgg.h"
#include <sstream>

using namespace veins;

Define_Module(veins::PCASRSUAppAgg);

PCASRSUAppAgg::~PCASRSUAppAgg() {}

void PCASRSUAppAgg::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);
    if (stage == 0) {
		n = 5;//聚合5条消息
		num = 0;//当前已接收到的消息个数
		
        rsuId = "RSU_" + to_string(myId);
        ecc.initSystem();  //初始化ECC（与车辆参数一致）
        EV_INFO << "RSU[" << myId << "] 初始化完成" << endl;
    }
}

// 接收车辆消息并存储，直到接收到指定的消息个数后再聚合，发送给as
void PCASRSUAppAgg::onSignS(PCASObuMsg* SignS) {
	if(num < n){
		num++;
    PCASObuMsg* obuMsg = check_and_cast<PCASObuMsg*>(SignS);
	// 解析车辆参数
    parseV(obuMsg);
    //std::cout << msg_s << timestamp_s << pseu_s << kp_s << endl;
	}
	else {//这里可能有点小瑕疵，如果5条消息之后就没有车再广播消息了，这个聚合消息就发不出去，实验先不考虑这种
		// 记录聚合开始时间
    auto aggStart = chrono::high_resolution_clock::now();

    // 聚合签名
    //std::cout << "jinrujuh" << endl;
    PCASSignature aggResult = ecc.aggSignature(n, kp_v, pseu_v, msg_v, timestamp_v,sign_v);
    //std::cout << "jucg"<< endl;

    // 计算聚合延迟
    auto aggEnd = chrono::high_resolution_clock::now();
    double aggDelay = chrono::duration<double, milli>(aggEnd - aggStart).count();

	 EV_INFO << "RSU[" << myId << "] 聚合OBU  " << n << "条消息"
            << "，聚合负载" << aggDelay << "ms" << endl;
    // 发送给AS
    sendSignedMsgAgg(aggResult,aggDelay);
    //std::cout << "fscg" << endl;
	//恢复初始状态，重新收集n条消息再聚合
		num = 1;
		kp_v.clear();
		pseu_v.clear();
		msg_v.clear();
		timestamp_v.clear();
		sign_v.clear();

		msg_s = "";
		timestamp_s = "";
		pseu_s = "";
		kp_s = "";
		Y_s = "";
		w_s = "";
		//push
		PCASObuMsg* obuMsg = check_and_cast<PCASObuMsg*>(SignS);
		// 解析车辆参数
		parseV(obuMsg);
	}
}

void PCASRSUAppAgg::parseV(PCASObuMsg* obuMsg) {//,vector<PCASKeyPair>& kp_v,vector<PCASPseudonym>& pseu_v,vector<string>& msg_v,vector<int>& timestamp_v,vector<PCASSignature>& sign_v
	//LAddress::L2Type obuId = obuMsg->getSenderId();
    //clear
    /*kp_v.clear();
    pseu_v.clear();
    msg_v.clear();
    timestamp_v.clear();
    sign_v.clear();*/

    /*msg_s = "";
    timestamp_s = "";
    pseu_s = "";
    kp_s = "";
    Y_s = "";
    w_s = "";*/

    string msgContent = obuMsg->getMsgContent();
	msg_s += msgContent + "$";
	msg_v.push_back(msgContent);
	
    int timestamp = obuMsg->getTimestamp();
	timestamp_s += to_string(timestamp) + "$";
	timestamp_v.push_back(timestamp);
   
    PCASPseudonym pseu = PCASPseudonym::fromString(std::string(obuMsg->getPseu()));
	pseu_s += std::string(obuMsg->getPseu()) + "$";
	pseu_v.push_back(pseu);
	
    PCASKeyPair kp = PCASKeyPair::fromString(std::string(obuMsg->getPk()));
	kp_s += std::string(obuMsg->getPk()) + "$";
	kp_v.push_back(kp);
	
    PCASSignature sig;
    sig.Y1i = unserialize_ecn(std::string(obuMsg->getSigY1()));
	Y_s += std::string(obuMsg->getSigY1()) + "$";
    sig.wi = unserialize_big(std::string(obuMsg->getSigW()));
	w_s += std::string(obuMsg->getSigW()) + "$";
	sign_v.push_back(sig);
}

// 发送聚合消息
void PCASRSUAppAgg::sendSignedMsgAgg(PCASSignature& aggResult,double aggDelay) {
    PCASAggSign* agg = new PCASAggSign();
    populateWSM(agg);
    agg->setAggY(serialize_ecn(aggResult.Y1i).c_str());
    agg->setAggW(serialize_big(aggResult.wi).c_str());
    agg->setPseuA(pseu_s.c_str());
    agg->setKpA(kp_s.c_str());
    agg->setMA(msg_s.c_str());
    agg->setTA(timestamp_s.c_str());
	agg->setYA(Y_s.c_str());
	agg->setWA(w_s.c_str());
	agg->setAggOverHead(aggDelay);
	agg->setSenderId(myId);

	sendDelayedDown(agg->dup(), uniform(0.01, 0.1)); //设置一个随机时延uniform(0.01, 0.1)避免冲突
    delete agg;
}

void PCASRSUAppAgg::onFeedBA(PCASFeedbackAgg* FBA) {
	PCASFeedbackAgg* feedback = check_and_cast<PCASFeedbackAgg*>(FBA);
    if (feedback->getTargetRsuId() != myId) return;  //过滤非目标反馈

    // 输出延迟统计
    EV_INFO << "RSU[" << myId << "] 收到AS[" << feedback->getAsId() << "]反馈：" 
            << (feedback->getVerifyResult() ? "验证通过" : "验证失败") << n << "条消息"
            << "，聚合负载：" << feedback->getAggOverHead() << "ms"
            << "，验证负载：" << feedback->getAggverifyOverHead() << "ms"
            << "，总延迟：" << feedback->getTotalDelay() << "ms" << endl;
}
