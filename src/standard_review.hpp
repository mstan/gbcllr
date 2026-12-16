#pragma once
// Engine callbacks only. Wire protocol and ownership discovery live in the
// pinned diagnostics core; presented-picture PNG encoding lives in the pinned
// presentation core. Neither is ever in a title or private wrapper.
#if GBCLLR_STANDARD_REVIEW
#include <recomp_diagnostics/review_server.h>
#include <functional>
#include <memory>
#include <cstdio>

class StandardReview {
    gbcllr::Machine *machine;
    bool &hold, &wants_play;
    uint8_t &buttons;
    std::array<uint8_t,SDL_NUM_SCANCODES> &keys;
    uint32_t *frame=nullptr;
    bool *running=nullptr;
    bool menu=false,await_resume=false,changed=false;
    std::string scene="none",pending;
    std::function<void(const char *)> capture;
    std::function<void()> reset;
    std::unique_ptr<RecompReviewServer,decltype(&recomp_review_destroy)> server{nullptr,recomp_review_destroy};
    template<class F> static bool safe(F action,char *error,size_t size) {
        try {action();return true;}catch(const std::exception &e){std::snprintf(error,size,"%s",e.what());return false;}
    }
public:
    StandardReview(gbcllr::Machine *m,bool &held,bool &play,uint8_t &b,
                   std::array<uint8_t,SDL_NUM_SCANCODES> &k):machine(m),hold(held),wants_play(play),buttons(b),keys(k) {
        const char *endpoint=std::getenv("RECOMP_REVIEW_ENDPOINT_FILE");
        if(!endpoint||!*endpoint)return;
        if(!machine) {
            std::fprintf(stderr,"standard review: linked sessions remain manual in protocol v1\n");return;
        }
        hold=true;
        RecompReviewConfig c{};c.engine="gbcllr";c.build_json="{\"purpose\":\"developer\",\"source\":\"" GBCLLR_REVIEW_BUILD "\"}";
        c.prepare="in_process";c.restart="relaunch_owner_play";c.user=this;
        c.status=[](void *u,RecompReviewStatus *s) {
            auto &v=*static_cast<StandardReview *>(u);s->frame=v.frame?*v.frame:0;s->scene=v.scene.c_str();
            s->paused=v.hold||v.menu;s->scripted_input=false;
            s->phase=!v.pending.empty()?"preparing":s->paused?(v.await_resume?"ready":"paused"):"running";
        };
        c.prepare_case=[](void *u,const char *,const char *,const char *args,char *error,size_t size) {
            auto &v=*static_cast<StandardReview *>(u);char path[32768];
            int found=recomp_review_json_string(args,"state",path,sizeof path);
            if(found<0){std::snprintf(error,size,"prepare.state must be a valid path string");return false;}
            if(found&&!path[0]){std::snprintf(error,size,"prepare.state cannot be empty");return false;}
            v.hold=true;v.await_resume=true;v.buttons=0;v.keys.fill(0);v.changed=true;
            v.pending=found?path:"";v.scene=found?"pending":"cold_start";return true;
        };
        c.pause=[](void *u,char *,size_t){auto &v=*static_cast<StandardReview *>(u);v.hold=true;v.changed=true;return true;};
        c.resume=[](void *u,char *,size_t) {
            auto &v=*static_cast<StandardReview *>(u);
            if(!v.pending.empty())return false;
            v.buttons=0;v.keys.fill(0);v.hold=false;v.wants_play=true;v.await_resume=false;v.changed=true;return true;
        };
        c.capture_png=[](void *u,const char *path,const char *,char *error,size_t size) {
            auto &v=*static_cast<StandardReview *>(u);
            return safe([&]{if(!v.capture)throw std::runtime_error("picture not ready");v.capture(path);},error,size);
        };
        c.request_quit=[](void *u){auto &v=*static_cast<StandardReview *>(u);if(v.running)*v.running=false;};
        char error[1024];server.reset(recomp_review_create_from_env(&c,error,sizeof error));
        if(!server)throw std::runtime_error(error);
    }
    template<class Capture,class Reset> bool poll(uint32_t &tick,bool &run,bool in_menu,Capture image,Reset fresh) {
        if(!server)return false;
        frame=&tick;running=&run;menu=in_menu;capture=image;reset=fresh;changed=false;
        // The prepare request was accepted/replied on an earlier poll. Restore
        // on the owner thread and expose the actual completion outcome.
        if(!pending.empty()) {
            auto path=std::exchange(pending,{});std::string error;
            try {
                if(!machine->restore(gbcllr::read_file(std::filesystem::u8path(path)),error))throw std::runtime_error(error);
                tick=0;reset();scene="restored";
            }catch(const std::exception &e){scene="failed";std::fprintf(stderr,"standard review prepare failed: %s\n",e.what());}
            changed=true;
        }
        recomp_review_poll(server.get());return changed;
    }
};
#endif
