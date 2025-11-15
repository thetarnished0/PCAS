#include "PCASOBUApp.h"
#include "veins/modules/mobility/traci/TraCIMobility.h"
#include <sstream>

using namespace veins;

Define_Module(veins::PCASOBUApp);

PCASOBUApp::~PCASOBUApp() {}

void PCASOBUApp::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);
    if (stage == 0) {
        // 1. 初始化车辆ID和PCAS组件
		//测试聚合签名时设置每个车辆只发送一个位置消息
		sendSignS = new cMessage("send signS");
        rid = "OBU_" + to_string(myId);
        ecc.initSystem();
        initPCAS();

        // 2. 定时发送消息（首次延迟0.1-0.3s，避免同时发送）
        scheduleAt(simTime() + uniform(0.1, 0.3), sendSignS);
    }
}

// 初始化PCAS（伪名、密钥）
void PCASOBUApp::initPCAS() {
    pseu = ecc.generatePseudonym(rid);
    keyPair = ecc.generateKeyPair(pseu);
    EV_INFO << "OBU[" << myId << "] 初始化完成，伪名：" << pseu.toString() << endl;
}

// 生成消息内容（车辆状态）
string PCASOBUApp::generateMsgContent() {
    TraCIMobility* traciMob = dynamic_cast<TraCIMobility*>(mobility);
    //Coord pos = traciMob->getCurrentPosition();
    //double speed = traciMob->getCurrentSpeed();
	
	Coord pos = traciMob->getPositionAt(simTime()); // 继承自BaseMobility，直接调用
	double speed = traciMob->getSpeed();
	
    return "speed:" + to_string(speed) + ",pos:" + to_string(pos.x) + "," + to_string(pos.y);
}

// 生成签名并发送消息
void PCASOBUApp::sendSignedMsg() {
	string msgContent = generateMsgContent();
    int timestamp = simTime().inUnit(SIMTIME_MS);
    // 记录签名开始时间（延迟检测）
    auto signStart = chrono::high_resolution_clock::now();

    // 生成签名
    PCASSignature sig = ecc.generateSignature(keyPair, pseu, msgContent, timestamp);

    // 4. 计算签名延迟
    auto signEnd = chrono::high_resolution_clock::now();
    lastSignDelay = chrono::duration<double, milli>(signEnd - signStart).count();

    // 5. 创建PCASObuMsg并填充字段
    PCASObuMsg* wsm = new PCASObuMsg();
    populateWSM(wsm);  //# 填充Veins基础字段（源地址、信道等）
    wsm->setPseu(pseu.toString().c_str());
    wsm->setPk(keyPair.toString().c_str());
    wsm->setSigY1(serialize_ecn(sig.Y1i).c_str());
    wsm->setSigW(serialize_big(sig.wi).c_str());
    wsm->setMsgContent(msgContent.c_str());
	wsm->setSignDelay(lastSignDelay);
    wsm->setTimestamp(timestamp);
    wsm->setSenderId(myId);

    //BaseFrame1609_4* WSM = new BaseFrame1609_4();
    //WSM->encapsulate(wsm);
    //populateWSM(WSM);
    //send(WSM,lowerLayerOut);
    // 6. 发送消息（广播给RSU）
    //sendDown(wsm->dup());  //lxx
	sendDelayedDown(wsm->dup(), uniform(0.01, 0.1)); //设置一个随机时延uniform(0.01, 0.1)避免冲突
    EV_INFO << "OBU[" << myId << "] 发送消息：" << msgContent 
            << "，签名延迟：" << lastSignDelay << "ms" << endl;
    EV_INFO << wsm->getPseu() << wsm->getPk() << wsm->getSigY1() << wsm->getSigW() << endl;
    delete wsm;
}

// 处理定时发送
void PCASOBUApp::handleSelfMsg(cMessage* msg) {
    if (strcmp(msg->getName(), "send signS") == 0) {
        sendSignedMsg();
        // 重新调度下一次发送
        //scheduleAt(simTime() + sendInterval / 1000.0, msg);
		cancelEvent(sendSignS);//取消自消息
    }
    else {
        DemoBaseApplLayer::handleSelfMsg(msg);
    }
}

// 接收RSU反馈
void PCASOBUApp::onFeedBS(PCASFeedbackMsg* FBS) {
    PCASFeedbackMsg* feedback = check_and_cast<PCASFeedbackMsg*>(FBS);
    if (feedback->getTargetObuId() != myId) return;  //# 过滤非目标反馈

    // 输出延迟统计
    EV_INFO << "OBU[" << myId << "] 收到RSU[" << feedback->getRsuId() << "]反馈：" 
            << (feedback->getVerifyResult() ? "验证通过" : "验证失败") 
            << "，签名延迟：" << feedback->getSignDelay() << "ms"
            << "，验证延迟：" << feedback->getVerifyDelay() << "ms"
            << "，总延迟：" << feedback->getTotalDelay() << "ms" << endl;
}

/*void PCASOBUApp::handleLowerMsg(cMessage* msg) {
    BaseFrame1609_4* WSM = check_and_cast<BaseFrame1609_4*>(msg);
    cPacket* enc = WSM->getEncapsulatedPacket();
    PCASFeedbackMsg* feedback = dynamic_cast<PCASFeedbackMsg*>(enc);
    onFeedBS(feedback);
}*/
