// THE OPENVPN ENGINE: the official OpenVPN 3 core (MPL 2.0) behind four functions for MotorOvpn.kt.
// It runs in the ":vpn" process, on a thread of its own, and asks Android for only two things:
// to keep a socket outside of the tunnel, and to open the tunnel. Nothing about the person's
// file goes to the log.
#include <client/ovpncli.cpp>
#include <jni.h>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
using namespace openvpn;

static std::string juntar(const std::vector<std::string> &v) { std::string s; for (auto &x : v) { if (!s.empty()) s += ' '; s += x; } return s; }

class Motor : public ClientAPI::OpenVPNClient {
  public:
    Motor(JNIEnv *e, jobject o) : env(e), obj(o) {
        jclass c = e->GetObjectClass(o);
        mProteger = e->GetMethodID(c, "proteger", "(I)Z");
        mMontar = e->GetMethodID(c, "montar", "(Ljava/lang/String;Ljava/lang/String;I)I");
        mEvento = e->GetMethodID(c, "evento", "(Ljava/lang/String;Z)V");
    }
    // All of these come on the thread of connect(), the one that owns env.
    bool socket_protect(openvpn_io::detail::socket_type s, std::string, bool) override { bool r = env->CallBooleanMethod(obj, mProteger, (jint)s); return !falhou() && r; }
    bool tun_builder_new() override { ends.clear(); dns.clear(); mtu = 0; return true; }
    bool tun_builder_set_layer(int l) override { return l == 3; }
    bool tun_builder_set_remote_address(const std::string &, bool) override { return true; }
    bool tun_builder_add_address(const std::string &a, int p, const std::string &, bool, bool) override { ends.push_back(a + "/" + std::to_string(p)); return true; }
    bool tun_builder_reroute_gw(bool, bool, unsigned int) override { return true; }          // the routes are ours: everything but the home network
    bool tun_builder_add_route(const std::string &, int, int, bool) override { return true; }
    bool tun_builder_exclude_route(const std::string &, int, int, bool) override { return true; }
    bool tun_builder_set_dns_options(const DnsOptions &o) override { for (auto &s : o.servers) for (auto &a : s.second.addresses) dns.push_back(a.address); return true; }
    bool tun_builder_set_mtu(int m) override { mtu = m; return true; }
    bool tun_builder_set_session_name(const std::string &) override { return true; }
    int tun_builder_establish() override {
        jstring a = env->NewStringUTF(juntar(ends).c_str()), d = env->NewStringUTF(juntar(dns).c_str());
        jint fd = env->CallIntMethod(obj, mMontar, a, d, (jint)mtu);
        if (falhou()) fd = -1;
        env->DeleteLocalRef(a); env->DeleteLocalRef(d);
        return fd;
    }
    bool tun_builder_persist() override { return true; }
    void tun_builder_teardown(bool) override {}
    bool pause_on_connection_timeout() override { return false; }
    void event(const ClientAPI::Event &ev) override {
        if (ev.name == "CONNECTED") ligado = true;
        else if (ev.name == "RECONNECTING" || ev.name == "DISCONNECTED") ligado = false;
        jstring n = env->NewStringUTF(ev.name.c_str());          // the info may carry addresses: it stays here
        env->CallVoidMethod(obj, mEvento, n, (jboolean)ev.fatal);
        falhou(); env->DeleteLocalRef(n);
    }
    void acc_event(const ClientAPI::AppCustomControlMessageEvent &) override {}
    void log(const ClientAPI::LogInfo &) override {}
    void external_pki_cert_request(ClientAPI::ExternalPKICertRequest &r) override { r.error = true; r.errorText = "none"; }
    void external_pki_sign_request(ClientAPI::ExternalPKISignRequest &r) override { r.error = true; r.errorText = "none"; }
    std::atomic<bool> ligado{false};
  private:
    bool falhou() { if (!env->ExceptionCheck()) return false; env->ExceptionClear(); return true; }
    JNIEnv *env; jobject obj; jmethodID mProteger, mMontar, mEvento;
    std::vector<std::string> ends, dns; int mtu = 0;
};
static std::mutex trava;
static Motor *atual;          // only while rodar() is inside connect()

static std::string texto(JNIEnv *e, jstring s) { if (!s) return ""; const char *c = e->GetStringUTFChars(s, nullptr); std::string r = c ? c : ""; if (c) e->ReleaseStringUTFChars(s, c); return r; }
static ClientAPI::Config conf(const std::string &t) {
    ClientAPI::Config c;
    c.content = t; c.guiVersion = "NuvioLegacyPlus"; c.tunPersist = true; c.compressionMode = "asym"; c.connTimeout = 0;
    c.enableNonPreferredDCAlgorithms = true;          // many free servers still run AES-CBC
    return c;
}
extern "C" {
// Stays here until the connection ends. Returns the kind of the end, "" when it was asked to stop.
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_MotorOvpn_rodar(JNIEnv *e, jobject o, jstring t, jstring u, jstring s) {
    std::string r;
    try {
        Motor m(e, o);
        auto v = m.eval_config(conf(texto(e, t)));
        if (v.error) return e->NewStringUTF("arquivo");
        if (!v.autologin) { ClientAPI::ProvideCreds c; c.username = texto(e, u); c.password = texto(e, s); if (m.provide_creds(c).error) return e->NewStringUTF("senha"); }
        { std::lock_guard<std::mutex> l(trava); atual = &m; }
        auto f = m.connect();
        { std::lock_guard<std::mutex> l(trava); atual = nullptr; }
        if (f.error) r = f.status.empty() ? "erro" : f.status;
    } catch (const std::exception &) { std::lock_guard<std::mutex> l(trava); atual = nullptr; r = "erro"; }
    return e->NewStringUTF(r.c_str());
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_MotorOvpn_parar(JNIEnv *, jobject) { std::lock_guard<std::mutex> l(trava); if (atual) atual->stop(); }
// {bytes in, bytes out, seconds since the last packet, or -1 when it is not connected}
JNIEXPORT jlongArray JNICALL Java_space_nuvio_nativelegacy_MotorOvpn_contas(JNIEnv *e, jobject) {
    jlong v[3] = {0, 0, -1};
    { std::lock_guard<std::mutex> l(trava);
      if (atual) { auto s = atual->transport_stats(); v[0] = s.bytesIn; v[1] = s.bytesOut; if (atual->ligado) v[2] = s.lastPacketReceived < 0 ? 0 : s.lastPacketReceived / 1024; } }
    jlongArray a = e->NewLongArray(3); if (a) e->SetLongArrayRegion(a, 0, 3, v);
    return a;
}
}
