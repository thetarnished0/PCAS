#include "PCASRSUApp.h"
#include <sstream>

using namespace veins;

Define_Module(veins::PCASRSUApp);

PCASRSUApp::~PCASRSUApp() {}

void PCASRSUApp::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);
    if (stage == 0) {
        rsuId = "RSU_" + to_string(myId);
        ecc.initSystem();  //初始化ECC（与车辆参数一致）
        EV_INFO << "RSU[" << myId << "] 初始化完成" << endl;
    }
}

// 接收车辆消息并验证
void PCASRSUApp::onSignS(PCASObuMsg* SignS) {
    PCASObuMsg* obuMsg = check_and_cast<PCASObuMsg*>(SignS);
    LAddress::L2Type obuId = obuMsg->getSenderId();
    string msgContent = obuMsg->getMsgContent();
    int timestamp = obuMsg->getTimestamp();
    // 1. 解析车辆参数
    PCASPseudonym pseu = PCASPseudonym::fromString(std::string(obuMsg->getPseu()));
    PCASKeyPair kp = PCASKeyPair::fromString(std::string(obuMsg->getPk()));
    PCASSignature sig;
    sig.Y1i = unserialize_ecn(std::string(obuMsg->getSigY1()));
    sig.wi = unserialize_big(std::string(obuMsg->getSigW()));

    // 2. 记录验证开始时间（延迟检测）
    auto verifyStart = chrono::high_resolution_clock::now();

    // 3. 验证签名
    bool verifyResult = ecc.verifySignature(sig, kp, pseu, msgContent, timestamp);

    // 4. 计算验证延迟和总延迟
    auto verifyEnd = chrono::high_resolution_clock::now();
    double verifyDelay = chrono::duration<double, milli>(verifyEnd - verifyStart).count();
    double totalDelay = verifyDelay + obuMsg->getSignDelay();  //假设signDelay从车辆消息携带

    // 5. 发送反馈给车辆
    sendFeedback(obuId, verifyResult, obuMsg->getSignDelay(), verifyDelay, totalDelay);

    // 输出验证结果
    EV_INFO << "RSU[" << myId << "] 验证OBU[" << obuId << "]消息：" 
            << (verifyResult ? "通过" : "失败") 
            << "，验证延迟：" << verifyDelay << "ms" << endl;
}

// 发送验证反馈
void PCASRSUApp::sendFeedback(LAddress::L2Type targetObuId, bool verifyResult, double signDelay, double verifyDelay, double totalDelay) {
    PCASFeedbackMsg* feedback = new PCASFeedbackMsg();
    populateWSM(feedback);
    feedback->setVerifyResult(verifyResult);
    feedback->setSignDelay(signDelay);
    feedback->setVerifyDelay(verifyDelay);
    feedback->setTotalDelay(totalDelay);
    feedback->setRsuId(myId);
    feedback->setTargetObuId(targetObuId);

    //BaseFrame1609_4* WSM = new BaseFrame1609_4();
    //WSM->encapsulate(feedback);
    //populateWSM(WSM);
    //send(WSM,lowerLayerOut);
    //sendDown(feedback->dup());
	sendDelayedDown(feedback->dup(), uniform(0.01, 0.1)); //设置一个随机时延uniform(0.01, 0.1)避免冲突
    delete feedback;
}

/*void PCASRSUApp::handleLowerMsg(cMessage* msg) {
    EV_INFO << "in the s";
    BaseFrame1609_4* WSM = check_and_cast<BaseFrame1609_4*>(msg);
    cPacket* enc = WSM->getEncapsulatedPacket();
    PCASObuMsg* obuMsg = dynamic_cast<PCASObuMsg*>(enc);
    onSignS(obuMsg);
}*/
