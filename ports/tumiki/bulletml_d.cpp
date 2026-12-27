// libBulletML for D: the C functions that Kenta Cho's games in D declare in import/bulletml.d
// (libbulletml_d), over shinichiro.h's C++ library. Written for the Pinedra ports.
#include "bulletmlparser.h"
#include "bulletmlparser-tinyxml.h"
#include "bulletmlrunner.h"

class RunnerD;
typedef double (*GetD)(RunnerD*);
typedef void (*DoD)(RunnerD*, double);

class RunnerD : public BulletMLRunner {
public:
    explicit RunnerD(BulletMLParser* p) : BulletMLRunner(p) { init(); }
    explicit RunnerD(BulletMLState* s) : BulletMLRunner(s) { init(); }

    GetD getBulletDirection_, getAimDirection_, getBulletSpeed_, getDefaultSpeed_, getRank_;
    GetD getBulletSpeedX_, getBulletSpeedY_, getRand_;
    DoD doChangeDirection_, doChangeSpeed_, doAccelX_, doAccelY_;
    void (*createSimpleBullet_)(RunnerD*, double, double);
    void (*createBullet_)(RunnerD*, BulletMLState*, double, double);
    int (*getTurn_)(RunnerD*);
    void (*doVanish_)(RunnerD*);

    virtual double getBulletDirection() { return get(getBulletDirection_); }
    virtual double getAimDirection() { return get(getAimDirection_); }
    virtual double getBulletSpeed() { return get(getBulletSpeed_); }
    virtual double getDefaultSpeed() { return get(getDefaultSpeed_); }
    virtual double getRank() { return get(getRank_); }
    virtual double getBulletSpeedX() { return get(getBulletSpeedX_); }
    virtual double getBulletSpeedY() { return get(getBulletSpeedY_); }
    virtual double getRand() { return getRand_ ? getRand_(this) : BulletMLRunner::getRand(); }
    virtual void createSimpleBullet(double d, double s) { if (createSimpleBullet_) createSimpleBullet_(this, d, s); }
    virtual void createBullet(BulletMLState* st, double d, double s) {
        if (createBullet_) createBullet_(this, st, d, s);
        else delete st;
    }
    virtual int getTurn() { return getTurn_ ? getTurn_(this) : 0; }
    virtual void doVanish() { if (doVanish_) doVanish_(this); }
    virtual void doChangeDirection(double v) { set(doChangeDirection_, v); }
    virtual void doChangeSpeed(double v) { set(doChangeSpeed_, v); }
    virtual void doAccelX(double v) { set(doAccelX_, v); }
    virtual void doAccelY(double v) { set(doAccelY_, v); }

private:
    double get(GetD f) { return f ? f(this) : 0; }
    void set(DoD f, double v) { if (f) f(this, v); }
    void init() {
        getBulletDirection_ = getAimDirection_ = getBulletSpeed_ = getDefaultSpeed_ = getRank_ = 0;
        getBulletSpeedX_ = getBulletSpeedY_ = getRand_ = 0;
        doChangeDirection_ = doChangeSpeed_ = doAccelX_ = doAccelY_ = 0;
        createSimpleBullet_ = 0; createBullet_ = 0; getTurn_ = 0; doVanish_ = 0;
    }
};

extern "C" {
BulletMLParserTinyXML* BulletMLParserTinyXML_new(const char* f) { return new BulletMLParserTinyXML(f); }
void BulletMLParserTinyXML_parse(BulletMLParserTinyXML* p) { p->build(); }
void BulletMLParserTinyXML_delete(BulletMLParserTinyXML* p) { delete p; }
// D has the parser as BulletMLParserTinyXML_new gave it
RunnerD* BulletMLRunner_new_parser(BulletMLParserTinyXML* p) { return new RunnerD(static_cast<BulletMLParser*>(p)); }
RunnerD* BulletMLRunner_new_state(BulletMLState* s) { return new RunnerD(s); }
void BulletMLRunner_delete(RunnerD* r) { delete r; }
void BulletMLRunner_run(RunnerD* r) { r->run(); }
bool BulletMLRunner_isEnd(RunnerD* r) { return r->isEnd(); }

#define SETTER(name, type) void BulletMLRunner_set_##name(RunnerD* r, type f) { r->name##_ = f; }
SETTER(getBulletDirection, GetD)
SETTER(getAimDirection, GetD)
SETTER(getBulletSpeed, GetD)
SETTER(getDefaultSpeed, GetD)
SETTER(getRank, GetD)
SETTER(getBulletSpeedX, GetD)
SETTER(getBulletSpeedY, GetD)
SETTER(getRand, GetD)
SETTER(doChangeDirection, DoD)
SETTER(doChangeSpeed, DoD)
SETTER(doAccelX, DoD)
SETTER(doAccelY, DoD)
void BulletMLRunner_set_createSimpleBullet(RunnerD* r, void (*f)(RunnerD*, double, double)) { r->createSimpleBullet_ = f; }
void BulletMLRunner_set_createBullet(RunnerD* r, void (*f)(RunnerD*, BulletMLState*, double, double)) { r->createBullet_ = f; }
void BulletMLRunner_set_getTurn(RunnerD* r, int (*f)(RunnerD*)) { r->getTurn_ = f; }
void BulletMLRunner_set_doVanish(RunnerD* r, void (*f)(RunnerD*)) { r->doVanish_ = f; }
}
