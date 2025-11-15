#pragma once
#include <miracl/miracl.h>
#include <sstream>
#include <miracl/ecn.h>
#include <miracl/big.h>
#include <openssl/sha.h>
#include <string>
#include <vector>////////////聚合签名需要
#include "serialize.h"

using namespace std;

// secp256k1椭圆曲线6.1
#define SECP256K1_P const_cast<char*>("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F")
#define SECP256K1_B const_cast<char*>("0000000000000000000000000000000000000000000000000000000000000007")
#define SECP256K1_Q const_cast<char*>("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141")
#define SECP256K1_GX const_cast<char*>("79BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798")
#define SECP256K1_GY const_cast<char*>("483ADA7726A3C4655DA4FBFC0E1108A8FD17B448A68554199C47D08FFB10D4B8")

#define PREDEFINED_S1 const_cast<char*>("78A2F6D6E6C6B5A4B3C2D1E0F1A2B3C4D5E6F7A8B9C0D1E2F3A4B5C6D7E8F9A0")
#define PREDEFINED_S2 const_cast<char*>("1234567890ABCDEF01234567890ABCDEF01234567890ABCDEF01234567890ABCD")

#define HASH_LEN 32

extern Miracl precision;
extern miracl* mip;

// 车辆伪名结构体5.2.2
struct PCASPseudonym {
    ECn K_ij;  //K_ij = k_ij * G（k_ij本地生成）
    Big pid_ij;      //pid_ij = RID_i XOR H(s1*K_ij, T_ij)（s1本地生成）
    int T_ij;        //伪名有效期（3600s，论文5.2.2）
  
	string toString() const {
		return serialize_ecn(K_ij) + "|" + serialize_big(pid_ij) + "|" + to_string(T_ij);
	}
    static PCASPseudonym fromString(const string& s) {
        //std::cout << "in fromstring" << endl;
        PCASPseudonym p;
        vector<string> parts = split(s, '|');
        //std::cout << parts[0]<<"#####"<< parts[1]<< "######"<< parts[2] << endl;
        p.K_ij = unserialize_ecn(parts[0]);
        //std::cout << "hhhhelllllelllffffff" << endl;
		p.pid_ij = unserialize_big(parts[1]);
        p.T_ij = stoi(parts[2]);
        return p;
    }
};

// 车辆公钥5.2.5
struct PCASKeyPair {
    ECn D_ij;  //公钥D_ij = R_i + α_ij * X_i
    ECn R_i;   //公钥R_i = r_i * G（r_i本地生成）
	//私钥
	Big d_ij;
	Big x_i;
    string toString() const {
		return serialize_ecn(D_ij) + "|" + serialize_ecn(R_i);
    }
    static PCASKeyPair fromString(const string& s) {
        PCASKeyPair kp;
        vector<string> parts = split(s, '|');
        kp.D_ij = unserialize_ecn(parts[0]);
        kp.R_i = unserialize_ecn(parts[1]);
        return kp;
    }
};



// 签名结构体5.2.6
struct PCASSignature {
    ECn Y1i;  //Y1i = y1i * G（y1i随机数）
    Big wi;        //wi = [h3i*(d_ij+α_ij * x_i) + y1i*h4i] mod q
    string toString() const { 
		return serialize_ecn(Y1i) + "|" + serialize_big(wi);
	}
    static PCASSignature fromString(const string& s) {
        PCASSignature sig;
        vector<string> parts = split(s, '|');
        sig.Y1i = unserialize_ecn(parts[0]);
		sig.wi = unserialize_big(parts[1]);
        return sig;
    }
};

// ECC
class PCASECC {
public:
    PCASECC();
    ~PCASECC();

    // 1. 系统参数初始化（论文5.2.1：TA+KGC预生成，简化为本地生成）
    void initSystem();

    // 2. 生成车辆伪名（论文5.2.2：简化TA逻辑，本地生成s1）
    PCASPseudonym generatePseudonym(const string& rid);

    // 3. 生成车辆密钥对（论文5.2.4-5：x_i本地秘密值，d_ij本地部分密钥）
    PCASKeyPair generateKeyPair(const PCASPseudonym& pseu);

    // 4. 生成签名（论文5.2.6公式：wi = [h3i*(dij+αij*xi) + y1i*h4i] mod q）
    PCASSignature generateSignature(const PCASKeyPair& kp, const PCASPseudonym& pseu, const string& msg, int timestamp);

    // 5. 验证签名（论文5.2.7公式：wi*G - h4i*Y1i == h3i*(D_ij + h1ij*P_pub)）
    bool verifySignature(const PCASSignature& sig, const PCASKeyPair& kp, const PCASPseudonym& pseu, const string& msg, int timestamp);
	
	//聚合签名
	 PCASSignature aggSignature(const int n,const vector<PCASKeyPair>& kp, const vector<PCASPseudonym>& pseu, const vector<string>& msg, const vector<int> timestamp,const vector<PCASSignature>& sign);
	 
	 //聚合验证
	 bool verifyAggSignature(const int n,const vector<PCASKeyPair>& kp, const vector<PCASPseudonym>& pseu, const vector<string>& msg, const vector<ECn>& Y1i,const ECn& Y,const Big& w);

private:
	//miracl* mip;   //MIRACL实例
    ECn G;          //生成元G（secp256k1）
    Big a,b,p,q,px,py;    //椭圆曲线参数（p：有限域，q：G的阶，b：曲线参数）
    ECn P_pub;     // KGC公钥P_pub = s2 * G（s2本地生成，简化KGC）
    Big s1, s2;    // TA私钥s1、KGC私钥s2（本地生成，简化逻辑）

    // 哈希函数（论文3.1：H1-H4，基于SHA256映射到Z_q*）
	// 函数：在原字符串 s 中删除所有字符 c
    //void removeCharInPlace(string& s, const char c);//lxx
	
    Big hashToZq(const string& input);
    Big H1(const PCASPseudonym& pseu, const ECn& R_i, const ECn& P_pub);  //H1(pseu, R_i, P_pub)
    Big H2(const PCASPseudonym& pseu, const ECn& X_i);  //H2(pseu, X_i)
    Big H3(const string& msg, const PCASPseudonym& pseu, const ECn& Y1i);  //H3(msg, pseu, Y1i)
    Big H4(const string& msg, const PCASPseudonym& pseu, const PCASKeyPair& kp, int timestamp);  //H4(msg, pseu, PK, t)
};
