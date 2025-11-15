#include "PCASASApp.h"
#include <sstream>

using namespace veins;

Define_Module(veins::PCASASApp);

PCASASApp::~PCASASApp() {}

void PCASASApp::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);
    if (stage == 0) {
        asId = "AS_" + to_string(myId);
        ecc.initSystem();  //初始化ECC（与车辆参数一致）
		n = 5;//聚合数目
        EV_INFO << "AS[" << myId << "] 初始化完成" << endl;
    }
}

// 接收聚合签名并验证
void PCASASApp::onSignAgg(PCASAggSign* SignA) {
    PCASAggSign* signA = check_and_cast<PCASAggSign*>(SignA);
    LAddress::L2Type rsuId = signA->getSenderId();
    // 解析参数
    //std::cout << "ksjx" << endl;
    parseRSU(signA);
    // 验证开始时间
    auto verifyStart = chrono::high_resolution_clock::now();
    // 验证签名
    //std::cout << "ksyz" << endl;
    bool verifyResult = ecc.verifyAggSignature(n,kp_v, pseu_v, msg_v, Y1i_v,Y,w);
    //std::cout << "yztg" << endl;

    // 计算验证延迟和总延迟
    auto verifyEnd = chrono::high_resolution_clock::now();
    double verifyDelay = chrono::duration<double, milli>(verifyEnd - verifyStart).count();
    double totalDelay = verifyDelay + signA->getAggOverHead(); 

	 EV_INFO << "AS[" << myId << "] 验证RSU[" << rsuId << "]消息：" << n << "条"
            << (verifyResult ? "通过" : "失败") 
            << "，验证延迟：" << verifyDelay << "ms" << endl;
    // 发送反馈给RSU
    sendFeedbackAgg(rsuId, verifyResult, signA->getAggOverHead(), verifyDelay, totalDelay);
    //clear
        kp_v.clear();
        pseu_v.clear();
        msg_v.clear();
        msg_v.clear();
        Y1i_v.clear();
}

void PCASASApp::parseRSU(PCASAggSign* SignA) {

	Y = unserialize_ecn(std::string(SignA->getAggY()));
	w = unserialize_big(std::string(SignA->getAggW()));
	
	vector<string>  kp_s = split(std::string(SignA->getKpA()), '$');
	//std::cout << kp_s[0] << "dlldd" << kp_s[1] << endl;
	vector<string>  pseu_s = split(std::string(SignA->getPseuA()), '$');
	vector<string>  msg_s = split(std::string(SignA->getMA()), '$');
	vector<string>  Y1i_s = split(std::string(SignA->getYA()), '$');
	//std::cout << "zifuhuacg"<< endl;
	for(int i = 0;i < n;i++) {
	    //std::cout << "jinruxunh"<< endl;
	    kp_v.push_back(PCASKeyPair::fromString(kp_s[i]));
		//kp_v[i] = PCASKeyPair::fromString(kp_s[i]);
		//std::cout << 1 << endl;
		pseu_v.push_back(PCASPseudonym::fromString(pseu_s[i]));
		//pseu_v[i] = PCASPseudonym::fromString(pseu_s[i]);
		//std::cout << 2 << endl;
		msg_v.push_back(msg_s[i]);
		//msg_v[i] = msg_s[i];
		//std::cout << 3 << endl;
		Y1i_v.push_back(unserialize_ecn(Y1i_s[i]));
		//Y1i_v[i] = unserialize_ecn(Y1i_s[i]);
		//std::cout << 4 << endl;
	}
}

// 发送验证反馈   
void PCASASApp::sendFeedbackAgg(LAddress::L2Type targetRsuId, bool verifyResult, double aggDelay, double verifyDelay, double totalDelay) {
    PCASFeedbackAgg* feedback = new PCASFeedbackAgg();
    populateWSM(feedback);
    feedback->setVerifyResult(verifyResult);
    feedback->setAggOverHead(aggDelay);
    feedback->setAggverifyOverHead(verifyDelay);
    feedback->setTotalDelay(totalDelay);
    feedback->setAsId(myId);
    feedback->setTargetRsuId(targetRsuId);

	sendDelayedDown(feedback->dup(), uniform(0.01, 0.1)); //设置一个随机时延uniform(0.01, 0.1)避免冲突
    delete feedback;
}
