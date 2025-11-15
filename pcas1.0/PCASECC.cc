#include "PCASECC.h"
#include <sstream>
#include <algorithm> // 包含 std::remove


Miracl precision(256, 16);
miracl* mip = &precision;


PCASECC::PCASECC() {
    mip->IOBASE = 16;  //16进制输入（secp256k1参数为16进制）
}

PCASECC::~PCASECC() { delete mip; }

// 系统参数初始化（论文5.2.1）
void PCASECC::initSystem() {
    // 加载secp256k1参数
	a=0;
	b=SECP256K1_B;
	p=SECP256K1_P;
	q=SECP256K1_Q;
	px=SECP256K1_GX;
	py=SECP256K1_GY;
	ecurve(a, b, p, MR_BEST);
	G = ECn(px, py);

    // 生成TA私钥s1、KGC私钥s2本地生成
    s1 = Big(PREDEFINED_S1);  // 从宏定义加载，车辆和RSU使用相同值
    s2 = Big(PREDEFINED_S2);

    // 生成KGC公钥P_pub = s2 * G 5.2.1
    P_pub = G;
    P_pub *= s2;
}

// 生成伪名（论文5.2.2）
PCASPseudonym PCASECC::generatePseudonym(const string& rid) {
    PCASPseudonym pseu;
    // 1. 车辆生成k_ij ∈ Z_q*，计算K_ij = k_ij * G
	Big k_ij = rand(q);
    ECn K = G;
    K *= k_ij;
    pseu.K_ij = K;

    // 2. 计算s1*K_ij（TA逻辑，简化本地计算）
    ECn s1K = pseu.K_ij;
    s1K *= s1;

    // 3. 计算pid_ij = RID_i XOR H(s1*K_ij, T_ij)（论文公式）
    pseu.T_ij = 3600;  //有效期1小时
    string input = serialize_ecn(s1K) + to_string(pseu.T_ij);
    Big h = hashToZq(input);
    pseu.pid_ij =  hashToZq(rid + serialize_big(h)); //文中需要异或，这样便于从假名中恢复真名

    return pseu;
}

// 生成密钥对5.2.4-5
PCASKeyPair PCASECC::generateKeyPair(const PCASPseudonym& pseu) {
    PCASKeyPair kp;
    // 1. 车辆生成秘密值x_i ∈ Z_q*，计算X_i = x_i * G
	kp.x_i = rand(q);
    ECn X = G;
    X *= kp.x_i;

    // 2. KGC生成部分密钥d_ij = r_i + s2*h1_ij（简化KGC逻辑，本地生成r_i）
	Big r_i = rand(q);
    ECn R = G;
    R *= r_i;  
    kp.R_i = R;

    Big h1_ij = H1(pseu, kp.R_i,P_pub);  //H1(pseu, R_i, P_pub)
    Big d_ij = r_i + s2 * h1_ij;  //d_ij = r_i + s2*h1_ij 私钥
	kp.d_ij = d_ij;

    // 3. 计算α_ij = H2(pseu, X_i)（论文5.2.5）
    Big alpha_ij = H2(pseu, X);

    ECn D = R;
    ECn alphaX = X;
    alphaX *= alpha_ij;
    D += alphaX;
    kp.D_ij = D;

    return kp;
}

// 生成签名5.2.6
PCASSignature PCASECC::generateSignature(const PCASKeyPair& kp, const PCASPseudonym& pseu, const string& msg, int timestamp) {
    PCASSignature sig;
	Big y1i = rand(q);
    ECn Y1 = G;
    Y1 *= y1i;
    sig.Y1i = Y1;
	
	ECn X_i = kp.x_i * G;
    // h3i = H3(msg, pseu, Y1i)、h4i = H4(msg, pseu, kp, timestamp)
	Big alpha_ij = H2(pseu, X_i);
    Big h3i = H3(msg, pseu, sig.Y1i);
    Big h4i = H4(msg, pseu, kp, timestamp);
	
    // wi = [h3i*(d_ij + alpha_ij * x_i) + y1i*h4i] mod q
    sig.wi = h3i * (kp.d_ij + alpha_ij * kp.x_i) + y1i * h4i;

    return sig;
}

// 验证签名wi*G - h4i*Y1i == h3i*(D_ij + h1ij*P_pub)
bool PCASECC::verifySignature(const PCASSignature& sig, const PCASKeyPair& kp, const PCASPseudonym& pseu, const string& msg, int timestamp) {
    // 计算h1ij = H1(pseu, R_i, P_pub)、h3i = H3(msg, pseu, Y1i)、h4i
    Big h1ij = H1(pseu, kp.R_i, P_pub);
    Big h3i = H3(msg, pseu, sig.Y1i);
    Big h4i = H4(msg, pseu, kp, timestamp);

    // wi*G - h4i*Y1i
    ECn left = G;
    left *= sig.wi;  //wi*G
    ECn h4Y1 = sig.Y1i;
    h4Y1 *= h4i;    //h4i*Y1i
    left -= h4Y1;   //wi*G - h4i*Y1i
	
    // h3i*(D_ij + h1ij*P_pub)
    ECn h1Ppub = P_pub;
    h1Ppub *= h1ij;         //h1ij*P_pub
    ECn D = kp.D_ij;
    //ECn D_plus_h1Ppub = D + h1Ppub;  // D_ij + h1ij*P_pub
	ECn D_plus_h1Ppub = D;
	D_plus_h1Ppub += h1Ppub;
    ECn right = D_plus_h1Ppub;
    right *= h3i;  

    return (left == right);
}

//聚合签名
PCASSignature PCASECC::aggSignature(const int n,const vector<PCASKeyPair>& kp, const vector<PCASPseudonym>& pseu, const vector<string>& msg, const vector<int> timestamp,const vector<PCASSignature>& sign) {
	ECn Y,temp;
	Big w(0);
	PCASSignature signA;
	for(int i = 0;i < n;i++) {
		Big h4 = H4(msg[i],pseu[i],kp[i],timestamp[i]);
		temp = h4*sign[i].Y1i;
		Y += temp;
		w += sign[i].wi;
	}
	signA.Y1i = Y;
	signA.wi = w;
	return signA;
}

//验证聚合签名
bool PCASECC::verifyAggSignature(const int n,const vector<PCASKeyPair>& kp, const vector<PCASPseudonym>& pseu, const vector<string>& msg, const vector<ECn>& Y1i,const ECn& Y,const Big& w){
	ECn right, r1;
    ECn left = w * G;
    left -= Y;
    for (int i = 0; i < n; i++) {
        Big h1 = H1(pseu[i],kp[i].R_i,P_pub);
        Big h3 = H3(msg[i],pseu[i],Y1i[i]);
		
        r1 = h1 * P_pub;
        r1 += kp[i].D_ij;
        r1*=h3;
        right += r1;
    }

    if (left == right) {
        return true;
    }
    return false;
}

// SHA256
Big PCASECC::hashToZq(const string& input) {
	stringstream st;
	st << input;
    size_t size = st.tellp();
    char* buff = new char[size];
    st.read(buff, size);
    unsigned char value[HASH_LEN];
    SHA256((unsigned char*)buff, size, value);
    st.str("");
    delete[] buff;
    return from_binary(HASH_LEN, (char*)value);
}

// H1-H4
Big PCASECC::H1(const PCASPseudonym& pseu, const ECn& R_i, const ECn& P_pub) {
    string input = pseu.toString() + serialize_ecn(R_i) + serialize_ecn(P_pub);
    return hashToZq(input);
}
Big PCASECC::H2(const PCASPseudonym& pseu, const ECn& X_i) {
    string input = pseu.toString() + serialize_ecn(X_i);
    return hashToZq(input);
}
Big PCASECC::H3(const string& msg, const PCASPseudonym& pseu, const ECn& Y1i) {
    string input = msg + pseu.toString() + serialize_ecn(Y1i);
    return hashToZq(input);
}
Big PCASECC::H4(const string& msg, const PCASPseudonym& pseu, const PCASKeyPair& kp, int timestamp) {
    string input = msg + pseu.toString() + kp.toString() + to_string(timestamp);
    return hashToZq(input);
}
