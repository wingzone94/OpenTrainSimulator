#include "RunSession.h"
#include "AutoDrive.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace ot::game {
using namespace sim;

RunSession::RunSession(Pack p, std::string digest)
    : bundle(std::move(p)), packHash(std::move(digest)) {}

std::unique_ptr<RunSession> RunSession::start(Pack pack, std::string digest,
    const std::string& service, const std::string& run, bool responsive) {
    if (!pack || digest.empty() || !data::isValidId(run)) return {};
    std::unique_ptr<RunSession> result(new RunSession(std::move(pack), std::move(digest)));
    std::vector<data::Diagnostic> errors;
    if (!result->simulation.initialize(*result->bundle, service, run, errors)) return {};
    result->simulation.setControlResponse(responsive);
    return result;
}

void RunSession::append(Op op, double a, double b, int flags) {
    log.push_back({simulation.currentSnapshot().tick, op, a, b, flags});
}

void RunSession::signal(SignalMode mode, std::optional<double> speed) {
    if (playing || (speed && (!std::isfinite(*speed) || *speed < 0))) return;
    append(Op::Signal, speed.value_or(0), 0, int(mode == SignalMode::Atc) | (speed ? 2 : 0));
    simulation.setSignalMode(mode, speed);
}

bool RunSession::correctOvershoot(){
    if(playing || !applyCorrection())return false;
    append(Op::Correct);
    return true;
}
bool RunSession::applyCorrection(){
    if(!simulation.correctOvershoot())return false;
    marks.observe(simulation,true);
    held=pending={};
    heldDistance=heldAssist=false;
    refreshAssist=true;
    return true;
}

void RunSession::retry() {
    if (!playing && simulation.currentSnapshot().phase == RunPhase::Failed) {
        append(Op::Retry);
        simulation.retryFromLastStop();
        marks.retry();
    }
}

bool RunSession::curtail(int call) {
    if (playing || call < 0 || !simulation.curtail(size_t(call))) return false;
    append(Op::Curtail, call);
    cut = call;
    return true;
}

bool RunSession::setAutomatic(bool on) {
    const auto phase=simulation.currentSnapshot().phase;
    refreshAssist=on;
    assistance=on && !playing && phase!=RunPhase::Failed && phase!=RunPhase::Completed;
    return assistance;
}

bool RunSession::finished() const {
    return playing && simulation.currentSnapshot().tick == endTick && cursor == log.size();
}

// Control operations use the cursor even while no simulation time elapses.
bool RunSession::apply() {
    const auto& s = simulation.currentSnapshot();
    while (cursor < log.size() && log[cursor].tick == s.tick) {
        const auto& e = log[cursor++];
        switch (e.op) {
        case Op::Controls:
            if (s.tick >= endTick || e.a > 1 || e.b > 1 || s.phase == RunPhase::Paused ||
                s.phase == RunPhase::Failed || s.phase == RunPhase::Completed) return false;
            heldDistance = (e.flags&DistanceFlag)!=0;
            heldAssist = (e.flags&AssistFlag)!=0;
            if (heldDistance && (s.phase!=RunPhase::Joining || (e.flags&1))) return false;
            held = {s.tick+1, e.a, e.b, bool(e.flags&1), false, bool(e.flags&2)};
            break;
        case Op::Signal:
            simulation.setSignalMode((e.flags&1) ? SignalMode::Atc : SignalMode::Normal,
                (e.flags&2) ? std::optional<double>(e.a) : std::nullopt);
            break;
        case Op::Pause: {
            Command toggle;
            toggle.pauseToggle = true;
            simulation.advanceFrame(0, toggle);
            break;
        }
        case Op::Retry:
            if (s.phase != RunPhase::Failed) return false;
            simulation.retryFromLastStop();
            marks.retry();
            break;
        case Op::TimingFault:
            simulation.advanceFrame(1, {});
            break;
        case Op::Correct:
            if(!applyCorrection())return false;
            break;
        case Op::Curtail:
            if (!simulation.curtail(size_t(e.a))) return false;
            cut = int(e.a);
            break;
        }
    }
    return true;
}

bool RunSession::consume() {
    const auto t = simulation.currentSnapshot().tick;
    if (t >= endTick) return false;
    held.targetTick = t+1;
    simulation.stepFixedTick(held,heldDistance?&approach:nullptr);
    marks.observe(simulation,heldAssist);
    held.joinInput = held.retryJoin = false;
    return simulation.currentSnapshot().tick == t+1 && apply();
}

int RunSession::advance(double dt, Command input, bool manualJoin) {
    if (playing) {
        if (finished()) return 0;
        // Only permit resuming a local playback timing fault.
        if (simulation.currentSnapshot().phase == RunPhase::Paused && input.pauseToggle)
            return simulation.advanceFrame(0, input);
        return simulation.advanceTicks(dt, [this](uint64_t) { return consume(); });
    }
    if (!std::isfinite(dt) || dt < 0 || !std::isfinite(input.throttle) ||
        !std::isfinite(input.brake) || input.throttle < 0 || input.throttle > 1 ||
        input.brake < 0 || input.brake > 1) return 0;
    if (dt > kMaxFrameDelayS || input.pauseToggle) {
        append(dt > kMaxFrameDelayS ? Op::TimingFault : Op::Pause);
        return simulation.advanceFrame(dt, input);
    }
    if (simulation.currentSnapshot().phase == RunPhase::Paused) return 0;
    // Driving input takes priority even when this frame has no full tick.
    if (input.throttle>0. || input.brake>0. || input.joinInput || input.retryJoin)assistance=false;
    pending.throttle = input.throttle;
    pending.brake = input.brake;
    pending.joinInput |= input.joinInput;
    pending.retryJoin |= input.retryJoin;
    return simulation.advanceTicks(dt, [this,manualJoin](uint64_t tick) {
        if (assistance) {
            pending=automaticInput(simulation,refreshAssist?nullptr:&held);
            refreshAssist=false;
        }
        const bool distance=manualJoin && !assistance &&
            simulation.currentSnapshot().phase==RunPhase::Joining;
        // Do not let a final coupling notch depart on the next substep.
        if (manualJoin && !distance && !assistance) pending={};
        pending.targetTick = tick;
        // Older tapes keep their format when resumed, without the assist mark.
        const bool assisted=assistance && simulation.controlResponse();
        if (heldDistance!=distance || heldAssist!=assisted || held.throttle != pending.throttle || held.brake != pending.brake ||
            pending.joinInput || pending.retryJoin)
            append(Op::Controls, pending.throttle, pending.brake,
                int(pending.joinInput) | (pending.retryJoin ? 2 : 0) | (distance ? DistanceFlag : 0) | (assisted ? AssistFlag : 0));
        heldDistance=distance;
        heldAssist=assisted;
        simulation.stepFixedTick(pending,distance?&approach:nullptr);
        marks.observe(simulation,assistance);
        pending.joinInput = pending.retryJoin = false;
        held = pending;
        if (assistance && (simulation.currentSnapshot().phase==RunPhase::Completed ||
                           simulation.currentSnapshot().phase==RunPhase::Failed))assistance=false;
        return true;
    });
}

// The ordered input stream is the save. Reconstruct derived fields using the
// same physics instead of trusting serialized pointers, formations or events.
std::string RunSession::save() const {
    if (playing) return {};
    std::ostringstream out;
    out.imbue(std::locale::classic());
    const auto& svc = simulation.service();
    const auto s = simulation.exportSaveState();
    // Repeated subtraction of 1/60 from a four-step frame can leave
    // 2.08e-17 s. Only canonicalize sub-femtosecond roundoff in the save
    // header. No time is discarded in the live physics accumulator.
    const double remainder=s.accumulatorS<1.e-15?0.:s.accumulatorS;
    const bool extended = std::any_of(log.begin(),log.end(),[](const Entry& e){return (e.flags&DistanceFlag)!=0;});
    // physics4: jerk-limited controls. The formats below it stay readable.
    const char* physics=simulation.controlResponse()?"physics4 ":extended?"physics3 ":"physics2 ";
    out << std::setprecision(17) << "OTRUN 1 " << physics << packHash << ' ' << svc.id << ' '
        << s.runId << ' ' << svc.seed << ' ' << svc.formationId << ' ' << s.tick << ' '
        << remainder << ' ' << int(pending.joinInput) + 2*int(pending.retryJoin)
        << ' ' << log.size() << '\n';
    size_t seq = 0;
    for (const auto& e : log)
        out << seq++ << ' ' << e.tick << ' ' << int(e.op) << ' ' << e.a << ' ' << e.b << ' ' << e.flags << '\n';
    const auto body = out.str();
    return data::sha256Hex(body) + "\n" + body;
}

std::unique_ptr<RunSession> RunSession::open(Pack pack, const std::string& digest,
    const std::string& service, const std::string& bytes, bool playback) {
    if (bytes.size() < 66 || bytes.size() > 64*1024*1024 || bytes[64] != '\n' ||
        bytes.substr(0,64) != data::sha256Hex(std::string_view(bytes).substr(65))) return {};
    std::istringstream in(bytes.substr(65));
    in.imbue(std::locale::classic());
    std::string tag, physics, hash, id, run, formation;
    uint64_t seed, ticks;
    size_t count;
    int version, edges;
    double remainder;
    if (!(in >> tag >> version >> physics >> hash >> id >> run >> seed >> formation
          >> ticks >> remainder >> edges >> count) || tag != "OTRUN" || version != 1 ||
        (physics != "physics2" && physics != "physics3" && physics != "physics4") || hash != digest || id != service || ticks > 4000000 ||
        count > 2000000 || edges < 0 || edges > 3 || !std::isfinite(remainder) || remainder < 0) return {};
    const bool responsive = physics=="physics4";
    const int controlFlags = responsive?15:physics=="physics3"?7:3;
    auto result = start(pack, digest, service, run, responsive);
    if (!result || result->simulation.service().seed != seed ||
        result->simulation.service().formationId != formation) return {};
    result->endTick = ticks;
    for (size_t i=0; i<count; ++i) {
        Entry e{};
        size_t seq;
        int op;
        if (!(in >> seq >> e.tick >> op >> e.a >> e.b >> e.flags) || seq != i ||
            e.tick > ticks || (i && e.tick < result->log.back().tick) ||
            op < 0 || op > int(Op::Correct) || !std::isfinite(e.a) || !std::isfinite(e.b) ||
            e.a < 0 || e.b < 0 || e.flags < 0 || e.flags > (op==int(Op::Controls)?controlFlags:3)) return {};
        e.op = Op(op);
        result->log.push_back(e);
    }
    if (!(in >> std::ws).eof() || !result->apply()) return {};
    for (uint64_t i=0; i<ticks; ++i)
        if (!result->consume()) return {};
    if (result->cursor != count) return {};
    if (playback) {
        auto replay = start(pack, digest, service, run, responsive);
        if (!replay) return {};
        replay->playing = true;
        replay->endTick = ticks;
        replay->log = std::move(result->log);
        if (!replay->apply()) return {};
        return replay;
    }
    auto state = result->simulation.exportSaveState();
    state.accumulatorS = remainder;
    std::vector<data::Diagnostic> errors;
    if (!result->simulation.restoreSaveState(state, errors)) return {};
    result->pending.joinInput = edges&1;
    result->pending.retryJoin = edges&2;
    return result;
}
} // namespace ot::game
