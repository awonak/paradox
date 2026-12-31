/**
 * paradox.cpp — Paradox DSP Firmware for Hermetic Modular Alchemy Lab
 *
 * Control Surface & UI:
 *   Page 1 ("who is" tone generator):
 *     - Default layer (kPageVar): Controls VaR (0..127) of the 6 parameters
 *       (A, P, >RM, >FM, M>, DEL).
 *     - Latched sub-page (kPageRnd): Pressing B2 toggles (.Latch) between
 *       VaR and RnD (0..127) of the 6 parameters.
 *   Page 2 ("here?" reverb):
 *     - Pressing B1 toggles (.Cycle) between "who is" and "here?"
 *       (SizE, AsyM, Decay, Mix, HP, LP).
 *   Button 3 (B3):
 *     - Tap: Enters/exits modal 16-slot Preset Save/Load mode (K1-K4 display
 *       the 16 slots as 4 segments/knob, K5 selects slot with pot catch, K6
 *       selects Save [left] or Load [right], B3 long-press commits).
 *     - Hold with B2 (2 s): Enters Settings.
 */

#include <algorithm>
#include <cmath>

#include "alchemy/host_link/host.h"
#include "alchemy/hw/alchemy_lab.h"
#include "alchemy/led/ring_frame.h"
#include "alchemy/led/signal.h"
#include "alchemy/surface/control_loop.h"
#include "alchemy/surface/cv_matrix.h"
#include "alchemy/surface/jack.h"
#include "alchemy/surface/page.h"
#include "alchemy/surface/pager.h"
#include "alchemy/surface/param_lock.h"
#include "alchemy/surface/presets.h"
#include "alchemy/surface/settings.h"
#include "alchemy/surface/virtual_button.h"
#include "alchemy/surface/virtual_knob.h"
#include "daisy_seed.h"

#include "paradox_dsp.h"
#include "paradox_palette.h"
#include "paradox_snapshots.h"

using namespace alchemy;

enum : uint8_t {
    kPageVar     = 0,
    kPageRnd     = 1,
    kPageReverb  = 2,
    kNumAppPages = 3,
};

/* ── Custom Page 1 Ring Renderer Forward Declarations ───────────────────────
 */
struct WhoRingCtx {
    uint8_t ch;
};

static WhoRingCtx who_ring_ctx[paradox_dsp::kNumChannels] = {
    {paradox_dsp::kChA},  {paradox_dsp::kChP}, {paradox_dsp::kChRM},
    {paradox_dsp::kChFM}, {paradox_dsp::kChM}, {paradox_dsp::kChDEL},
};

static void RenderWhoRing(LedPanel &panel, uint8_t pot, const ArcGeometry &geo,
                          float norm, uint32_t t_ms, void *ctx);
static void RenderReverbCatchPip(LedPanel &panel, uint8_t pot,
                                 const ArcGeometry &geo, float norm,
                                 uint32_t t_ms, void *ctx);

/* ── Page 0: "who is" Tone Generator — VaR (0..127) ──────────────────────── */
static VirtualKnob p1_a_var =
    VirtualKnob(kPotTopLeft, "A")
        .Linear(0.f, 127.f)
        .Ident("who.a.var")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChA]));

static VirtualKnob p1_p_var =
    VirtualKnob(kPotTopRight, "P")
        .Linear(0.f, 127.f)
        .Ident("who.p.var")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChP]));

static VirtualKnob p1_rm_var =
    VirtualKnob(kPotMiddleLeft, ">RM")
        .Linear(0.f, 127.f)
        .Ident("who.rm.var")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChRM]));

static VirtualKnob p1_fm_var =
    VirtualKnob(kPotMiddleRight, ">FM")
        .Linear(0.f, 127.f)
        .Ident("who.fm.var")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChFM]));

static VirtualKnob p1_m_var =
    VirtualKnob(kPotBottomLeft, "M>")
        .Linear(0.f, 127.f)
        .Ident("who.m.var")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChM]));

static VirtualKnob p1_del_var =
    VirtualKnob(kPotBottomRight, "DEL")
        .Linear(0.f, 127.f)
        .Ident("who.del.var")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChDEL]));

/* ── Page 1: "who is" Tone Generator — RnD (0..127, Latched on B2) ───────── */
static VirtualKnob p1_a_rnd =
    VirtualKnob(kPotTopLeft, "A RND")
        .Linear(0.f, 127.f)
        .Ident("who.a.rnd")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChA]));

static VirtualKnob p1_p_rnd =
    VirtualKnob(kPotTopRight, "P RND")
        .Linear(0.f, 127.f)
        .Ident("who.p.rnd")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChP]));

static VirtualKnob p1_rm_rnd =
    VirtualKnob(kPotMiddleLeft, ">RM RND")
        .Linear(0.f, 127.f)
        .Ident("who.rm.rnd")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChRM]));

static VirtualKnob p1_fm_rnd =
    VirtualKnob(kPotMiddleRight, ">FM RND")
        .Linear(0.f, 127.f)
        .Ident("who.fm.rnd")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChFM]));

static VirtualKnob p1_m_rnd =
    VirtualKnob(kPotBottomLeft, "M> RND")
        .Linear(0.f, 127.f)
        .Ident("who.m.rnd")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChM]));

static VirtualKnob p1_del_rnd =
    VirtualKnob(kPotBottomRight, "DEL RND")
        .Linear(0.f, 127.f)
        .Ident("who.del.rnd")
        .Ring(Custom(RenderWhoRing, &who_ring_ctx[paradox_dsp::kChDEL]));

/* ── Page 2: "here?" Reverb Controls ─────────────────────────────────────── */
static VirtualKnob p2_size = VirtualKnob(kPotTopLeft, "SizE")
                                 .Linear(0.f, 4.f)
                                 .Ident("here.size")
                                 .Ring(Level(paradox_palette::kKnobReverb))
                                 .Overdraw(RenderReverbCatchPip);

static VirtualKnob p2_asym =
    VirtualKnob(kPotTopRight, "AsyM")
        .Linear(-4.f, 4.f)
        .Ident("here.asym")
        .Ring(Bipolar(paradox_palette::kAsymPos, paradox_palette::kAsymNeg,
                      paradox_palette::kAsymCenter))
        .Overdraw(RenderReverbCatchPip);

static VirtualKnob p2_decay = VirtualKnob(kPotMiddleLeft, "Decay")
                                  .Linear(0.f, 100.f)
                                  .Ident("here.decay")
                                  .Ring(Level(paradox_palette::kKnobReverb))
                                  .Overdraw(RenderReverbCatchPip);

static VirtualKnob p2_mix = VirtualKnob(kPotMiddleRight, "Mix")
                                .Linear(0.f, 1.f)
                                .Ident("here.mix")
                                .Ring(Level(paradox_palette::kKnobReverb))
                                .Overdraw(RenderReverbCatchPip);

static VirtualKnob p2_hp = VirtualKnob(kPotBottomLeft, "HP")
                               .Linear(0.f, 127.f)
                               .Ident("here.hp")
                               .Ring(Level(paradox_palette::kKnobReverb))
                               .Overdraw(RenderReverbCatchPip);

static VirtualKnob p2_lp = VirtualKnob(kPotBottomRight, "LP")
                               .Linear(0.f, 130.f)
                               .Ident("here.lp")
                               .Ring(Level(paradox_palette::kKnobReverb))
                               .Overdraw(RenderReverbCatchPip);

/* ── Pages ───────────────────────────────────────────────────────────────── */
static Page page_var =
    Page(kPageVar)
        .Name("who is (VaR)")
        .Color(paradox_palette::kPageVarIndicator)
        .Help("Triangle-folded phase offset (0..127) for the 8-voice `who is` "
              "parameters. Rises from 0 to peak value at noon (64), then "
              "mirror-folds back down toward 127.")
        .Knobs(p1_a_var, p1_p_var, p1_rm_var, p1_fm_var, p1_m_var, p1_del_var);

static Page page_rnd =
    Page(kPageRnd)
        .Name("who is (RnD)")
        .Color(paradox_palette::kPageRndIndicator)
        .Knobs(p1_a_rnd, p1_p_rnd, p1_rm_rnd, p1_fm_rnd, p1_m_rnd, p1_del_rnd);

static Page page_reverb =
    Page(kPageReverb)
        .Name("here?")
        .Color(paradox_palette::kPageReverbIndicator)
        .Knobs(p2_size, p2_asym, p2_decay, p2_mix, p2_hp, p2_lp);

/* ── SDK Surfaces ────────────────────────────────────────────────────────── */
static AlchemyLab  hw;
static ControlLoop loop(hw);

static Pager pager = Pager(kNumAppPages, kNumPots)
                         .Cycle(hw.buttons[kButtonB1], kPageVar, kPageReverb)
                         .Latch(hw.buttons[kButtonB2], kPageVar, kPageRnd);

using Locks = ParamLock<kNumAppPages * kNumPots>;
static uint16_t DSY_SDRAM_BSS lock_arena[Locks::kArenaSamples];
static Locks                  locks(hw.buttons[kButtonB1], pager,
                                    LockArena{lock_arena, sizeof(lock_arena)});
static Presets                presets(hw.seed.qspi);
static Settings               settings(hw, &pager);
static CvMatrix               cv_matrix(kNumCvInputs);
static hostlink::Host host(presets, "paradox", "Paradox", "0.2.0", "v0.13.0");

/* ── HostLink Panel Metadata (Jacks & Buttons) ───────────────────────────── */
static Jack j_in_l =
    Jack("J1", "Audio In L", JackSig::AudioIn)
        .Short("IN L")
        .Help("Left external audio input, mono-summed with In R and blended "
              "into the `here?` reverb via Mix.")
        .SeeAlso(p2_mix);

static Jack j_in_r =
    Jack("J2", "Audio In R", JackSig::AudioIn)
        .Short("IN R")
        .Help("Right external audio input, mono-summed with In L and blended "
              "into the `here?` reverb via Mix.")
        .SeeAlso(p2_mix);

static Jack j_cv_a =
    Jack("J3", "A CV", JackSig::CvBi)
        .Short("A")
        .Help("Bipolar ±5 V CV modulating the `who is` Amplitude (`A`) VaR "
              "parameter.")
        .SeeAlso(p1_a_var);

static Jack j_cv_p =
    Jack("J4", "P CV", JackSig::CvBi)
        .Short("P")
        .Help("Bipolar ±5 V CV modulating the `who is` Pitch (`P`) VaR "
              "parameter.")
        .SeeAlso(p1_p_var);

static Jack j_cv_rm =
    Jack("J5", ">RM CV", JackSig::CvBi)
        .Short(">RM")
        .Help("Bipolar ±5 V CV modulating the `who is` Ring Mod (`>RM`) VaR "
              "parameter.")
        .SeeAlso(p1_rm_var);

static Jack j_cv_fm =
    Jack("J6", ">FM CV", JackSig::CvBi)
        .Short(">FM")
        .Help("Bipolar ±5 V CV modulating the `who is` FM Index (`>FM`) VaR "
              "parameter.")
        .SeeAlso(p1_fm_var);

static Jack j_cv_m =
    Jack("J7", "M> CV", JackSig::CvBi)
        .Short("M>")
        .Help("Bipolar ±5 V CV modulating the `who is` Mod Bus Send (`M>`) "
              "VaR parameter.")
        .SeeAlso(p1_m_var);

static Jack j_cv_del =
    Jack("J8", "DEL CV", JackSig::CvBi)
        .Short("DEL")
        .Help("Bipolar ±5 V CV modulating the `who is` Feedback Delay (`DEL`) "
              "VaR parameter.")
        .SeeAlso(p1_del_var);

static Jack j_out_l =
    Jack("J9", "Audio Out L", JackSig::AudioOut)
        .Short("OUT L")
        .Help("Left stereo output from the `here?` cross-coupled comb reverb "
              "and per-voice AGC leveler.");

static Jack j_out_r =
    Jack("J10", "Audio Out R", JackSig::AudioOut)
        .Short("OUT R")
        .Help("Right stereo output from the `here?` cross-coupled comb reverb "
              "and per-voice AGC leveler.");

static VirtualButton host_btn_b1 =
    VirtualButton("b1", "Page / Lock")
        .Role(VirtualButton::Role::Modal)
        .Action("tap", "Cycle who is / here?")
        .Action("hold+knob", "Record / Clear Param Lock")
        .Help("Cycles between Page 1 (`who is`) and Page 2 (`here?`). Hold "
              "while moving a knob to record or clear a looping parameter "
              "lock.");

static VirtualButton host_btn_b2 =
    VirtualButton("b2", "VaR / RnD")
        .Role(VirtualButton::Role::Modal)
        .Action("tap", "Toggle VaR / RnD layer")
        .Action("hold+b3", "Open Settings")
        .Help("Latches Page 1 (`who is`) between the `VaR` center layer and "
              "the `RnD` bipolar spread & seed-reroll layer. Inactive on "
              "Page 2 (`here?`). Hold with B3 to open Settings.");

/* ── Custom Page 1 ("who is") VaR / RnD Compositional Ring Renderer ──────── */
namespace {

inline bool TimeBefore(uint32_t now, uint32_t target) {
    return static_cast<int32_t>(target - now) > 0;
}

inline bool TimeReached(uint32_t now, uint32_t target) {
    return static_cast<int32_t>(now - target) >= 0;
}

struct Deadline {
    uint32_t until_ms = 0u;
    bool     active   = false;

    void Arm(uint32_t now, uint32_t dur_ms) {
        until_ms = now + dur_ms;
        active   = true;
    }

    void Clear() { active = false; }

    bool Active(uint32_t now) {
        if (active && TimeReached(now, until_ms))
            active = false;
        return active;
    }

    uint32_t Remaining(uint32_t now) const {
        return (active && TimeBefore(now, until_ms)) ? (until_ms - now) : 0u;
    }
};

struct GhostTracker {
    float    last_phys     = -1.0f;
    uint8_t  last_page     = 0xFFu;
    Deadline show_deadline = {};
    bool     was_caught    = true;
};

constexpr uint32_t kReseedBurstMs = 160u;
constexpr uint32_t kGhostHoldMs   = 450u;
constexpr uint32_t kGhostFadeMs   = 180u;
constexpr float    kGhostMoveEps  = 0.012f;

Deadline     reseed_deadline[paradox_dsp::kNumChannels] = {};
uint32_t     reseed_epoch[paradox_dsp::kNumChannels]    = {};
GhostTracker ghost_state[kNumPots]                      = {};
const VirtualKnob *const kWhoVarKnobs[paradox_dsp::kNumChannels] = {
    &p1_a_var, &p1_p_var, &p1_rm_var, &p1_fm_var, &p1_m_var, &p1_del_var,
};

const VirtualKnob *const kWhoRndKnobs[paradox_dsp::kNumChannels] = {
    &p1_a_rnd, &p1_p_rnd, &p1_rm_rnd, &p1_fm_rnd, &p1_m_rnd, &p1_del_rnd,
};

} // namespace

static void RenderWhoRing(LedPanel &panel, uint8_t pot, const ArcGeometry &geo,
                          float /*norm*/, uint32_t t_ms, void *ctx) {
    if (!ctx || geo.arc_leds == 0u)
        return;

    const uint8_t ch = static_cast<const WhoRingCtx *>(ctx)->ch;
    if (ch >= paradox_dsp::kNumChannels)
        return;

    const uint8_t active_page = pager.ActivePage();
    const bool    is_rnd_page = (active_page == kPageRnd);

    const float var_norm = std::clamp(kWhoVarKnobs[ch]->Norm(), 0.0f, 1.0f);
    const float rnd_norm = std::clamp(kWhoRndKnobs[ch]->Norm(), 0.0f, 1.0f);
    const float rnd_val  = kWhoRndKnobs[ch]->Value();

    /* Emphasize the RnD arc on the RnD layer while keeping the VaR pip at full
     * brightness on both layers so it stays clearly legible inside the arc. */
    const float rnd_gain      = is_rnd_page ? 0.78f : 0.42f;
    const float scatter_gain  = is_rnd_page ? 0.45f : 0.30f;
    const float shimmer_depth = (is_rnd_page ? 0.42f : 0.30f) * rnd_norm;

    RingFrame f;
    f.Begin(geo);

    const uint8_t n         = f.NumLeds();
    const float   arc_span  = static_cast<float>(n - 1u);
    const float   center_f  = var_norm * arc_span;
    const float   half_span = 0.5f * rnd_norm * arc_span;
    const float   reach     = half_span + 0.5f;

    /* 1. Clamped bipolar RnD spread + 8-voice hash scatter + FieldShimmer. */
    if (rnd_norm > 0.004f) {
        float voice_dens[RingFrame::kMaxLeds] = {};
        if (const float *hashes = paradox_dsp::GetChannelVoiceHashes(ch)) {
            for (size_t v = 0; v < paradox_dsp::kNumVoices; ++v) {
                const float offset_leds =
                    ((hashes[v] - 0.5f * rnd_val) / 127.0f) * arc_span;
                const float pos_v =
                    std::clamp(center_f + offset_leds, 0.0f, arc_span);
                const uint8_t k0   = static_cast<uint8_t>(pos_v);
                const uint8_t k1   = std::min<uint8_t>(k0 + 1u, n - 1u);
                const float   frac = pos_v - static_cast<float>(k0);
                voice_dens[k0] += (1.0f - frac);
                voice_dens[k1] += frac;
            }
        }

        const FieldDesc shimmer_desc = FieldShimmer(75u);

        for (uint8_t k = 0u; k < n; ++k) {
            const float dist = std::fabs(static_cast<float>(k) - center_f);

            if (dist < reach) {
                const float edge_aa = std::min(1.0f, reach - dist);
                const float taper   = 1.0f - 0.55f * (dist / reach);
                f.Add(k, paradox_palette::kRndHalo, edge_aa * taper * rnd_gain);

                const float cluster = std::min(1.0f, voice_dens[k] * 0.45f);
                if (cluster > 0.0f) {
                    f.Add(k, paradox_palette::kVoiceScatter,
                          edge_aa * cluster * scatter_gain);
                }

                const float m =
                    FieldEval(shimmer_desc, static_cast<uint32_t>(k) + ch * 16u,
                              t_ms, -1.0f);
                f.Dim(k, 1.0f - shimmer_depth * m);
            }
        }
    }

    /* 2. Re-seed sparkle burst (~160 ms) confined to the bipolar RnD arc at
     *    12% brightness when turning RnD rolls new seeds. */
    if (paradox_dsp::ConsumeChannelReseed(ch)) {
        reseed_deadline[ch].Arm(t_ms, kReseedBurstMs);
        ++reseed_epoch[ch];
    }
    if (rnd_norm > 0.004f && reseed_deadline[ch].Active(t_ms)) {
        const float env =
            static_cast<float>(reseed_deadline[ch].Remaining(t_ms)) /
            static_cast<float>(kReseedBurstMs);
        const uint32_t bucket = reseed_epoch[ch] * 8u + (t_ms / 32u);
        for (uint8_t k = 0u; k < n; ++k) {
            const float dist = std::fabs(static_cast<float>(k) - center_f);
            if (dist >= reach)
                continue;
            const float h = Hash01(static_cast<uint32_t>(k) + ch * 19u, bucket);
            if (h > 0.52f) {
                const float edge_aa = std::min(1.0f, reach - dist);
                const float intensity =
                    0.12f * edge_aa * ((h - 0.52f) / 0.48f) * env;
                f.Add(k, paradox_palette::kReseedSpark, intensity);
            }
        }
    }

    /* 3. Foreground VaR indicator:
     *    Narrow single-LED pip with smoothstep two-tap crossfade between
     *    adjacent LEDs (source-over composited so it glides smoothly across
     *    both empty rings and the RnD halo without dark gaps or trails). */
    const uint8_t k0 =
        std::min<uint8_t>(static_cast<uint8_t>(center_f), n - 1u);
    const uint8_t k1 =
        std::min<uint8_t>(static_cast<uint8_t>(k0 + 1u), n - 1u);
    const float frac =
        std::clamp(center_f - static_cast<float>(k0), 0.0f, 1.0f);
    const float w1 = (k1 != k0) ? (frac * frac * (3.0f - 2.0f * frac)) : 0.0f;
    const float w0 = 1.0f - w1;

    if (w0 > 0.0f) {
        f.Dim(k0, 1.0f - w0);
        f.Add(k0, paradox_palette::kVarColor, w0);
    }
    if (w1 > 0.0f) {
        f.Dim(k1, 1.0f - w1);
        f.Add(k1, paradox_palette::kVarColor, w1);
    }

    /* 4. Custom pot-catch UX:
     *    - Caught: illuminate 6 o'clock BottomPip in active page color.
     *      On the VaR page, ramp BottomPip brightness via Tri01(var_norm)^2
     *      (12% at extremes -> 100% at midpoint peak, with gentle apex breath)
     *      to signal the triangle-folded VaR response.
     *    - Uncaught: BottomPip off; show a dim turning ghost pip at physical
     *      pot position only while the user turns the pot until caught. */
    if (pot < kNumPots) {
        const PotState ps   = pager.State(active_page, pot);
        const float    phys = loop.Phys()[pot];
        GhostTracker  &gt   = ghost_state[pot];

        if (gt.last_page != active_page || gt.last_phys < 0.0f ||
            (gt.was_caught && !ps.caught)) {
            gt.last_phys = phys;
            gt.show_deadline.Clear();
        } else if (!ps.caught) {
            if (std::fabs(phys - gt.last_phys) > kGhostMoveEps) {
                gt.last_phys = phys;
                gt.show_deadline.Arm(t_ms, kGhostHoldMs);
            }
        } else {
            gt.last_phys = phys;
            gt.show_deadline.Clear();
        }
        gt.last_page  = active_page;
        gt.was_caught = ps.caught;

        if (ps.caught) {
            float bottom_gain = 1.0f;
            if (!is_rnd_page) {
                const float fold = Tri01(var_norm);
                bottom_gain      = 0.12f + 0.88f * (fold * fold);
                if (fold >= 0.96f) {
                    const float pulse =
                        FieldEval(FieldPulse(1400u), 0u, t_ms, -1.0f);
                    bottom_gain *= (1.0f - 0.22f * pulse);
                }
            }
            PipDesc bottom_desc;
            bottom_desc.color = is_rnd_page
                                    ? paradox_palette::kPageRndIndicator
                                    : paradox_palette::kVarColor;
            f.Pip(Region::BottomPip, bottom_desc, 0.0f, bottom_gain);
        } else if (gt.show_deadline.Active(t_ms)) {
            const float fade = std::min(
                1.0f, static_cast<float>(gt.show_deadline.Remaining(t_ms)) /
                          static_cast<float>(kGhostFadeMs));
            PipDesc ghost_desc;
            ghost_desc.color   = paradox_palette::kGhostPip;
            ghost_desc.smooth  = true;
            ghost_desc.compose = PipCompose::Add;
            f.Pip(Region::Full, ghost_desc, phys, 0.45f * fade);
        }
    }

    /* 2-arg Emit skips the SDK's default white arc catch pip. */
    f.Emit(panel, pot);
}

/* Page 2 ("here?") overdraw: keep the stock SDK arc and white catch pip while
 * illuminating the 6 o'clock BottomPip in the page color whenever the pot is
 * caught (active), matching Page 1's bottom-pip catch indicator. */
static void RenderReverbCatchPip(LedPanel &panel, uint8_t pot,
                                 const ArcGeometry &geo, float /*norm*/,
                                 uint32_t /*t_ms*/, void * /*ctx*/) {
    if (pot >= kNumPots || geo.arc_leds == 0u)
        return;

    const PotState ps = pager.State(kPageReverb, pot);
    if (!ps.caught)
        return;

    RingFrame f;
    f.BeginOverlay(geo);
    PipDesc bottom_desc;
    bottom_desc.color = paradox_palette::kPageReverbIndicator;
    f.Pip(Region::BottomPip, bottom_desc, 0.0f, 1.0f);
    f.Emit(panel, pot);
}

/* ── 16-Slot Preset Management & B3 Modal Save/Load UI ───────────────────── */
class WhoSeeds : public Serializable {
  public:
    size_t SerializedSize() const override {
        return paradox_dsp::kNumChannels * 2u;
    }

    void Serialize(uint8_t *out) const override { paradox_dsp::GetSeeds(out); }

    bool Deserialize(const uint8_t *in) override {
        paradox_dsp::SetSeeds(in);
        return true;
    }

    uint32_t SchemaHash() const override { return 0x57534431u; /* 'WSD1' */ }
};

static WhoSeeds who_seeds;

static constexpr uint8_t  kNumPresetSlots       = Presets::kNumSlots; /* 16 */
static constexpr uint32_t kPresetLoadHoldMs     = 700u;
static constexpr uint32_t kPresetSaveHoldMs     = 1000u;
static constexpr uint32_t kPresetConfirmFlashMs = 300u;
static constexpr uint32_t kPersistSlotDelayMs   = 1500u;
static constexpr float    kPresetEntryMoveEps   = 0.025f;
static constexpr float    kK5SlotHysteresis     = 0.12f;
static constexpr float    kK6SaveThreshold      = 0.48f;
static constexpr float    kK6LoadThreshold      = 0.52f;

/* 4 symmetric segments across the 13-LED arc (0..12, 7:30 -> 4:30) with 1-LED
 * dark gaps at indices 3, 6 (noon), and 9. Bottom 3 LEDs remain off. */
static constexpr uint8_t kSlotSegBounds[4][2] = {
    {0u, 2u},
    {4u, 5u},
    {7u, 8u},
    {10u, 12u},
};

/* Dedicated 2-sector ping-pong QSPI store (8 KiB) right below factory
 * calibration (0x9075F000) to remember the active preset slot across power
 * cycles without touching calibration or the 16 user preset slots. */
static constexpr uintptr_t kLastSlotFlashBase =
    kV2CalQspiAddr - 2u * kPresetSectorSize; /* 0x9075D000..0x9075EFFF */

static constexpr uint32_t kLastSlotTag = 0x50445853u; /* 'PDXS' */

struct LastSlotRecord {
    uint32_t tag;
    uint8_t  slot;
    uint8_t  pad[3];
};

static PresetStore<LastSlotRecord, 1u> last_slot_store;
static PresetGestureUi                *settings_preset_ui   = nullptr;
static bool                            prev_settings_commit = false;

static_assert(paradox_dsp::kNumFactorySnapshots == kNumPresetSlots,
              "Factory snapshot count must match QSPI preset slot count");

static uint8_t  current_preset_slot   = 0u;
static uint8_t  persisted_preset_slot = 0u;
static uint32_t persist_slot_after_ms = 0u;

/* Snapshot of active performance-page stored values captured at the end of
 * every non-preset frame so entering B3 Save/Load mode freezes all 6 knobs. */
static uint8_t last_perf_page            = kPageVar;
static float   last_perf_stored[kNumPots] = {};

struct PresetModeState {
    bool     active           = false;
    bool     confirming       = false;
    bool     is_save          = false; /* false = Load (default), true = Save */
    uint8_t  selected_slot    = 0u;
    uint8_t  committed_slot   = 0u;
    bool     committed_save   = false;
    Deadline confirm_deadline = {};

    /* K5 (kPotBottomLeft) slot selector with Page-1-style pot catch. */
    PotState     k5_pot   = {};
    GhostTracker k5_ghost = {};

    /* K6 (kPotBottomRight) Save/Load hemisphere selector with safe entry. */
    bool  k6_awake      = false;
    float k6_entry_phys = 0.5f;

    /* Frozen performance-page state restored while modal is open. */
    uint8_t saved_page             = kPageVar;
    float   saved_stored[kNumPots] = {};

    /* Poll -> Frame handoff flags. */
    bool pending_enter  = false;
    bool pending_cancel = false;
    bool pending_commit = false;

    /* B3 1 kHz button edge & hold tracking. */
    bool     b3_prev_pressed   = false;
    bool     b3_chord_poisoned = false;
    bool     b3_hold_committed = false;
    bool     b3_hold_active    = false;
    uint32_t b3_press_start_ms = 0u;
};

static PresetModeState preset_mode;

static void PersistCurrentSlotNow() {
    LastSlotRecord rec = {kLastSlotTag, current_preset_slot, {0u, 0u, 0u}};
    if (last_slot_store.Save(0u, rec))
        persisted_preset_slot = current_preset_slot;
}

static inline float NormRange(float v, float lo, float hi) {
    return std::clamp((v - lo) / (hi - lo), 0.0f, 1.0f);
}

static void ApplyFactorySnapshot(uint8_t snap_idx, const float *phys) {
    if (snap_idx >= paradox_dsp::kNumFactorySnapshots)
        snap_idx = 0;

    const auto &s = paradox_dsp::kFactorySnapshots[snap_idx];
    paradox_dsp::ApplySnapshotSeeds(s);

    // Pages 0 & 1: "who is" VaR & RnD (0..127 -> normalized 0..1)
    const paradox_dsp::ChannelSnap *chs[paradox_dsp::kNumChannels] = {
        &s.A, &s.P, &s.RM, &s.FM, &s.M, &s.DEL};
    for (uint8_t ch = 0u; ch < paradox_dsp::kNumChannels; ++ch) {
        pager.SetStored(kPageVar, kWhoVarKnobs[ch]->Pot(),
                        NormRange(chs[ch]->var, 0.f, 127.f), phys);
        pager.SetStored(kPageRnd, kWhoRndKnobs[ch]->Pot(),
                        NormRange(chs[ch]->rnd, 0.f, 127.f), phys);
    }

    // Page 2: "here?" Reverb (keep current Mix setting so cycling presets
    // doesn't override external audio blend)
    pager.SetStored(kPageReverb, kPotTopLeft, NormRange(s.size, 0.f, 4.f),
                    phys);
    pager.SetStored(kPageReverb, kPotTopRight, NormRange(s.asym, -4.f, 4.f),
                    phys);
    pager.SetStored(kPageReverb, kPotMiddleLeft, NormRange(s.decay, 0.f, 100.f),
                    phys);
    pager.SetStored(kPageReverb, kPotBottomLeft, NormRange(s.hp, 0.f, 127.f),
                    phys);
    pager.SetStored(kPageReverb, kPotBottomRight, NormRange(s.lp, 0.f, 130.f),
                    phys);
}

static void DrawSlotSegment(uint8_t slot, LedPanel::Rgb color) {
    for (uint8_t p = 0u; p < kNumPots; ++p)
        hw.leds.ClearRing(p);

    const uint8_t target_pot = static_cast<uint8_t>(slot / 4u);
    const uint8_t target_seg = static_cast<uint8_t>(slot % 4u);
    if (target_pot >= 4u)
        return;

    RingFrame f;
    f.Begin(hw.Arc());
    for (uint8_t k = kSlotSegBounds[target_seg][0];
         k <= kSlotSegBounds[target_seg][1] && k < f.NumLeds(); ++k) {
        f.Set(k, color);
    }
    f.Emit(hw.leds, target_pot);
}

static void PollB3PresetMode(uint32_t t_ms) {
    const bool b1 = hw.buttons[kButtonB1].Pressed();
    const bool b2 = hw.buttons[kButtonB2].Pressed();
    const bool b3 = hw.buttons[kButtonB3].Pressed();

    /* Settings (B2+B3 2 s hold) always takes precedence: cleanly dismiss
     * Save/Load mode if active and poison B3 until released. */
    if (settings.IsActive()) {
        if (preset_mode.active || preset_mode.pending_enter) {
            preset_mode.active         = false;
            preset_mode.confirming     = false;
            preset_mode.pending_enter  = false;
            preset_mode.pending_cancel = false;
            preset_mode.pending_commit = false;
            preset_mode.b3_hold_active = false;
        }
        if (b3)
            preset_mode.b3_chord_poisoned = true;
        if (!b3 && preset_mode.b3_prev_pressed) {
            preset_mode.b3_chord_poisoned = false;
            preset_mode.b3_hold_committed = false;
        }
        preset_mode.b3_prev_pressed = b3;
        return;
    }

    /* Guard B2+B3 Settings chord so neither B2 nor B3 fires on an aborted
     * chord. */
    if (b2 && b3) {
        preset_mode.b3_chord_poisoned = true;
        preset_mode.b3_hold_active    = false;
        pager.ConsumeButton();
    }

    /* Modal isolation: swallow B1 & B2 page/layer navigation while in
     * Save/Load mode so buttons underneath cannot switch pages. */
    if (preset_mode.active || preset_mode.pending_enter) {
        pager.ConsumeButton();
    }

    if (b3 && !preset_mode.b3_prev_pressed) {
        preset_mode.b3_press_start_ms = t_ms;
        preset_mode.b3_chord_poisoned = b1 || b2;
        preset_mode.b3_hold_committed = false;
        preset_mode.b3_hold_active    = false;
    }

    if (b3 && !preset_mode.b3_chord_poisoned && preset_mode.active &&
        !preset_mode.confirming && !preset_mode.b3_hold_committed) {
        preset_mode.b3_hold_active = true;
        const uint32_t hold_target =
            preset_mode.is_save ? kPresetSaveHoldMs : kPresetLoadHoldMs;
        if (TimeReached(t_ms, preset_mode.b3_press_start_ms) &&
            (t_ms - preset_mode.b3_press_start_ms) >= hold_target) {
            preset_mode.pending_commit    = true;
            preset_mode.b3_hold_committed = true;
            preset_mode.b3_hold_active    = false;
        }
    }

    if (!b3 && preset_mode.b3_prev_pressed) {
        preset_mode.b3_hold_active = false;
        if (!preset_mode.b3_chord_poisoned && !preset_mode.b3_hold_committed) {
            if (!preset_mode.active && !preset_mode.pending_enter) {
                preset_mode.pending_enter = true;
            } else if (preset_mode.active && !preset_mode.confirming) {
                preset_mode.pending_cancel = true;
            }
        }
        preset_mode.b3_chord_poisoned = false;
        preset_mode.b3_hold_committed = false;
    }

    preset_mode.b3_prev_pressed = b3;
}

static VirtualButton preset_button =
    VirtualButton("b3", "Save / Load")
        .Role(VirtualButton::Role::Modal)
        .Action("tap", "Enter / Cancel Preset Mode")
        .Action("hold", "Commit Load (0.7 s) / Save (1.0 s)")
        .Action("hold+b2", "Open Settings")
        .Help("Tap to enter or cancel 16-slot Preset Save/Load mode (K1-K4 "
              "show the 16 slots, K5 selects slot with pot catch, K6 selects "
              "Save [left] or Load [right]). Hold while in Preset mode to "
              "commit Load (0.7 s) or Save (1.0 s), or hold with B2 to open "
              "Settings.");

static void RestoreFrozenPerformancePage(const float *phys) {
    for (uint8_t p = 0u; p < kNumPots; ++p) {
        pager.SetStored(preset_mode.saved_page, p, preset_mode.saved_stored[p],
                        phys);
    }
}

static void UpdateParams() {
    const uint32_t now  = daisy::System::GetNow();
    const float   *phys = loop.Phys();

    /* 1. Enter B3 modal Preset Save/Load mode. */
    if (preset_mode.pending_enter) {
        preset_mode.pending_enter  = false;
        preset_mode.pending_cancel = false;
        preset_mode.pending_commit = false;

        preset_mode.saved_page = last_perf_page;
        for (uint8_t p = 0u; p < kNumPots; ++p)
            preset_mode.saved_stored[p] = last_perf_stored[p];
        RestoreFrozenPerformancePage(phys);

        preset_mode.active        = true;
        preset_mode.confirming    = false;
        preset_mode.is_save       = false; /* Always default to Load. */
        preset_mode.selected_slot = current_preset_slot;

        /* Arm K5 pot-catch safely at the currently loaded slot. */
        preset_mode.k5_pot = PotState{};
        preset_mode.k5_pot.stored =
            static_cast<float>(preset_mode.selected_slot) /
            static_cast<float>(kNumPresetSlots - 1u);
        InitCatch(preset_mode.k5_pot, phys[kPotBottomLeft]);

        preset_mode.k5_ghost            = GhostTracker{};
        preset_mode.k5_ghost.last_phys  = phys[kPotBottomLeft];
        preset_mode.k5_ghost.was_caught = preset_mode.k5_pot.caught;

        /* Safe K6 entry: stay in Load until K6 moves past deadband. */
        preset_mode.k6_awake      = false;
        preset_mode.k6_entry_phys = phys[kPotBottomRight];
    }

    /* 2. Run modal Preset Save/Load isolation, knob controls, and actions. */
    if (preset_mode.active) {
        /* Freeze all 6 synth knobs against pager.Update() having just run. */
        RestoreFrozenPerformancePage(phys);

        if (preset_mode.pending_cancel) {
            preset_mode.pending_cancel = false;
            preset_mode.active         = false;
            preset_mode.confirming     = false;
            pager.LockPage(preset_mode.saved_page, phys);
        } else if (preset_mode.confirming) {
            if (!preset_mode.confirm_deadline.Active(now)) {
                preset_mode.active     = false;
                preset_mode.confirming = false;
                pager.LockPage(preset_mode.saved_page, phys);
            }
        } else {
            /* K5 (kPotBottomLeft): slot selection with pot catch + hysteresis.
             */
            UpdateCatch(preset_mode.k5_pot, phys[kPotBottomLeft], now);
            if (preset_mode.k5_pot.caught) {
                const float pos =
                    std::clamp(preset_mode.k5_pot.stored, 0.0f, 1.0f) *
                    static_cast<float>(kNumPresetSlots - 1u);
                while (preset_mode.selected_slot + 1u < kNumPresetSlots &&
                       pos >= static_cast<float>(preset_mode.selected_slot) +
                                  0.5f + kK5SlotHysteresis) {
                    ++preset_mode.selected_slot;
                }
                while (preset_mode.selected_slot > 0u &&
                       pos <= static_cast<float>(preset_mode.selected_slot) -
                                  0.5f - kK5SlotHysteresis) {
                    --preset_mode.selected_slot;
                }
            }

            /* K6 (kPotBottomRight): left = Save, right = Load (with safe-entry
             * deadband and 4% center hysteresis). */
            const float k6_phys = phys[kPotBottomRight];
            if (!preset_mode.k6_awake &&
                std::fabs(k6_phys - preset_mode.k6_entry_phys) >
                    kPresetEntryMoveEps) {
                preset_mode.k6_awake = true;
            }
            if (preset_mode.k6_awake) {
                if (k6_phys <= kK6SaveThreshold)
                    preset_mode.is_save = true;
                else if (k6_phys >= kK6LoadThreshold)
                    preset_mode.is_save = false;
            }

            /* Execute long-press Load or Save commit. */
            if (preset_mode.pending_commit) {
                preset_mode.pending_commit = false;
                const uint8_t slot         = preset_mode.selected_slot;
                preset_mode.committed_slot = slot;
                preset_mode.committed_save = preset_mode.is_save;

                if (preset_mode.is_save) {
                    presets.Save(slot);
                    current_preset_slot = slot;
                    PersistCurrentSlotNow();
                } else {
                    if (!presets.Load(slot))
                        ApplyFactorySnapshot(slot, phys);
                    current_preset_slot   = slot;
                    persist_slot_after_ms = now + kPersistSlotDelayMs;

                    /* Snapshot newly loaded values so they stay frozen during
                     * the confirmation flash. */
                    preset_mode.saved_page = pager.ActivePage();
                    for (uint8_t p = 0u; p < kNumPots; ++p) {
                        preset_mode.saved_stored[p] =
                            pager.Stored(preset_mode.saved_page, p);
                    }
                    pager.LockPage(preset_mode.saved_page, phys);
                }

                preset_mode.confirming = true;
                preset_mode.confirm_deadline.Arm(now, kPresetConfirmFlashMs);
            }
        }
    }

    /* Debounced persistence of the active slot after browsing settles. */
    if (current_preset_slot != persisted_preset_slot &&
        TimeReached(now, persist_slot_after_ms)) {
        PersistCurrentSlotNow();
    }

    /* Only allow a channel's RnD seeds to reroll when we are actively on the
     * RnD page (never during Save/Load mode) and that pot is both caught and
     * awake from genuine user motion (InitCatch sets awake = false on page
     * switch / preset load even when a pot snaps within ±kCatchTolerance). */
    uint8_t allow_reseed_mask = 0u;
    if (!preset_mode.active && pager.ActivePage() == kPageRnd) {
        for (uint8_t ch = 0u; ch < paradox_dsp::kNumChannels; ++ch) {
            const PotState ps = pager.State(kPageRnd, kWhoRndKnobs[ch]->Pot());
            if (ps.caught && ps.awake)
                allow_reseed_mask |= static_cast<uint8_t>(1u << ch);
        }
    }

    paradox_dsp::SetToneParams(
        {
            p1_a_var.Value(),
            p1_p_var.Value(),
            p1_rm_var.Value(),
            p1_fm_var.Value(),
            p1_m_var.Value(),
            p1_del_var.Value(),
            p1_a_rnd.Value(),
            p1_p_rnd.Value(),
            p1_rm_rnd.Value(),
            p1_fm_rnd.Value(),
            p1_m_rnd.Value(),
            p1_del_rnd.Value(),
        },
        allow_reseed_mask);

    paradox_dsp::SetReverbParams({
        p2_size.Value(),
        p2_asym.Value(),
        p2_decay.Value(),
        p2_hp.Value(),
        p2_lp.Value(),
        p2_mix.Value(),
    });

    paradox_dsp::UpdateControlRate();

    /* Capture latest clean performance-page stored values for modal freeze. */
    if (!preset_mode.active) {
        last_perf_page = pager.ActivePage();
        for (uint8_t p = 0u; p < kNumPots; ++p)
            last_perf_stored[p] = pager.Stored(last_perf_page, p);
    }
}

static void RenderPresetUi(uint32_t t_ms) {
    /* Keep current_preset_slot synced if the user loads/saves a slot from
     * the Settings PresetGestureUi screen. */
    if (settings_preset_ui) {
        const auto &gs = settings_preset_ui->GestureState();
        const bool  committed =
            (gs.phase == PresetGesturePhase::FlashConfirm) && gs.last_ok;
        if (committed && !prev_settings_commit && gs.slot < kNumPresetSlots) {
            current_preset_slot   = gs.slot;
            persist_slot_after_ms = t_ms + 250u;
        }
        prev_settings_commit = committed;
    }

    if (settings.IsActive())
        return;

    constexpr LedPanel::Rgb kLedOff = {0u, 0u, 0u};

    /* ── A. B3 Modal Preset Save/Load Overlay ───────────────────────────── */
    if (preset_mode.active) {
        hw.leds.Clear();

        const ArcGeometry &geo = hw.Arc();
        const bool show_save   = preset_mode.confirming
                                     ? preset_mode.committed_save
                                     : preset_mode.is_save;
        const LedPanel::Rgb action_color =
            show_save ? paradox_palette::kPresetSaveColor
                      : paradox_palette::kPresetLoadColor;

        float hold_prog = 0.0f;
        if (!preset_mode.confirming && preset_mode.b3_hold_active &&
            TimeReached(t_ms, preset_mode.b3_press_start_ms)) {
            const uint32_t hold_target =
                preset_mode.is_save ? kPresetSaveHoldMs : kPresetLoadHoldMs;
            hold_prog = std::clamp(
                static_cast<float>(t_ms - preset_mode.b3_press_start_ms) /
                    static_cast<float>(hold_target),
                0.0f, 1.0f);
        }

        const float overlap_pulse =
            FieldEval(FieldPulse(1200u), 0u, t_ms, -1.0f);

        /* 1. K1-K4: 16-slot visual grid (4 segments per knob on 13-LED arc). */
        for (uint8_t pot = 0u; pot < 4u; ++pot) {
            RingFrame f;
            f.Begin(geo);
            for (uint8_t seg = 0u; seg < 4u; ++seg) {
                const uint8_t slot = static_cast<uint8_t>(pot * 4u + seg);
                LedPanel::Rgb c    = paradox_palette::kPresetSlotDim;

                if (preset_mode.confirming &&
                    slot == preset_mode.committed_slot) {
                    c = paradox_palette::kPresetConfirmFlash;
                } else if (slot == preset_mode.selected_slot &&
                           slot == current_preset_slot) {
                    c = LedPanel::Mix(paradox_palette::kPresetSlotLoaded,
                                      action_color, overlap_pulse);
                } else if (slot == preset_mode.selected_slot) {
                    c = action_color;
                } else if (slot == current_preset_slot) {
                    c = paradox_palette::kPresetSlotLoaded;
                }

                if (!preset_mode.confirming && hold_prog > 0.0f &&
                    slot == preset_mode.selected_slot) {
                    c = LedPanel::Mix(c, paradox_palette::kPresetConfirmFlash,
                                      hold_prog * 0.75f);
                }

                for (uint8_t k = kSlotSegBounds[seg][0];
                     k <= kSlotSegBounds[seg][1] && k < f.NumLeds(); ++k) {
                    f.Set(k, c);
                }
            }
            f.Emit(hw.leds, pot);
        }

        /* 2. K5 (kPotBottomLeft): smoothstep slot pip + Page-1-style pot catch
         *    (BottomPip lit when caught; dim turning ghost pip when uncaught).
         */
        {
            RingFrame f;
            f.Begin(geo);
            const uint8_t n = f.NumLeds();
            if (n > 1u) {
                const LedPanel::Rgb pip_color =
                    preset_mode.confirming ? paradox_palette::kPresetConfirmFlash
                                           : action_color;
                const float pos_norm =
                    preset_mode.k5_pot.caught
                        ? std::clamp(preset_mode.k5_pot.stored, 0.0f, 1.0f)
                        : (static_cast<float>(preset_mode.selected_slot) /
                           static_cast<float>(kNumPresetSlots - 1u));
                const float   center_f = pos_norm * static_cast<float>(n - 1u);
                const uint8_t k0 =
                    std::min<uint8_t>(static_cast<uint8_t>(center_f), n - 1u);
                const uint8_t k1 =
                    std::min<uint8_t>(static_cast<uint8_t>(k0 + 1u), n - 1u);
                const float frac =
                    std::clamp(center_f - static_cast<float>(k0), 0.0f, 1.0f);
                const float w1 =
                    (k1 != k0) ? (frac * frac * (3.0f - 2.0f * frac)) : 0.0f;
                const float w0 = 1.0f - w1;
                if (w0 > 0.0f)
                    f.Add(k0, pip_color, w0);
                if (w1 > 0.0f)
                    f.Add(k1, pip_color, w1);

                const float   phys = loop.Phys()[kPotBottomLeft];
                GhostTracker &gt   = preset_mode.k5_ghost;
                if (!preset_mode.k5_pot.caught) {
                    if (std::fabs(phys - gt.last_phys) > kGhostMoveEps) {
                        gt.last_phys = phys;
                        gt.show_deadline.Arm(t_ms, kGhostHoldMs);
                    }
                } else {
                    gt.last_phys = phys;
                    gt.show_deadline.Clear();
                }
                gt.was_caught = preset_mode.k5_pot.caught;

                if (preset_mode.k5_pot.caught) {
                    PipDesc bottom_desc;
                    bottom_desc.color = pip_color;
                    f.Pip(Region::BottomPip, bottom_desc, 0.0f, 1.0f);
                } else if (gt.show_deadline.Active(t_ms)) {
                    const float fade = std::min(
                        1.0f,
                        static_cast<float>(gt.show_deadline.Remaining(t_ms)) /
                            static_cast<float>(kGhostFadeMs));
                    PipDesc ghost_desc;
                    ghost_desc.color   = paradox_palette::kGhostPip;
                    ghost_desc.smooth  = true;
                    ghost_desc.compose = PipCompose::Add;
                    f.Pip(Region::Full, ghost_desc, phys, 0.45f * fade);
                }
            }
            f.Emit(hw.leds, kPotBottomLeft);
        }

        /* 3. K6 (kPotBottomRight): dim half-arc halo (left = Save, right = Load).
         */
        {
            RingFrame f;
            f.Begin(geo);
            const uint8_t n = f.NumLeds();
            if (n >= 13u) {
                const LedPanel::Rgb halo_color =
                    preset_mode.confirming
                        ? LedPanel::Mix(action_color,
                                        paradox_palette::kPresetConfirmFlash,
                                        0.55f)
                        : action_color;
                const float main_gain = preset_mode.confirming ? 0.42f : 0.28f;
                const float noon_gain = preset_mode.confirming ? 0.20f : 0.12f;

                if (show_save) {
                    for (uint8_t k = 0u; k <= 5u; ++k)
                        f.Add(k, halo_color, main_gain);
                    f.Add(6u, halo_color, noon_gain);
                } else {
                    f.Add(6u, halo_color, noon_gain);
                    for (uint8_t k = 7u; k <= 12u; ++k)
                        f.Add(k, halo_color, main_gain);
                }
            }
            f.Emit(hw.leds, kPotBottomRight);
        }

        /* 4. B3 indicator LED (Top = Save, Bottom = Load; B1 & B2 off). */
        LedPanel::Rgb b3_color = action_color;
        if (preset_mode.confirming) {
            b3_color = paradox_palette::kPresetConfirmFlash;
        } else if (hold_prog > 0.0f) {
            b3_color = LedPanel::Scale(
                LedPanel::Mix(action_color,
                              paradox_palette::kPresetConfirmFlash,
                              hold_prog * 0.85f),
                0.45f + 0.55f * hold_prog);
        }

        if (show_save) {
            hw.leds.SetButton(kButtonB3, LedPanel::ButtonLed::Top, b3_color);
            hw.leds.SetButton(kButtonB3, LedPanel::ButtonLed::Bottom, kLedOff);
        } else {
            hw.leds.SetButton(kButtonB3, LedPanel::ButtonLed::Top, kLedOff);
            hw.leds.SetButton(kButtonB3, LedPanel::ButtonLed::Bottom, b3_color);
        }
        return;
    }

    /* ── B. Performance Mode Button LEDs ──────────────────────────────────
     *    - B1 (single active LED): Top LED in VaR color on Page 1 ("who is"),
     *      Bottom LED in Electric Violet on Page 2 ("here?").
     *    - B2 (single active LED on Page 1): Top LED in VaR color on VaR layer,
     *      Bottom LED in RnD color on RnD layer (off on Page 2).
     *    - On Page 1, B1 & B2 dim/shimmer with the live Shared Mod Bus (steady
     *      at 100% when M> is silent).
     *    - B3 (Preset Save/Load trigger) remains completely off in Performance
     *      Mode. */
    const float mod_level = paradox_dsp::GetModBusLevel();
    const float mod_wave =
        (mod_level > 0.002f) ? paradox_dsp::GetModBusWave() : 0.0f;
    const FieldDesc shimmer = FieldShimmer(55u);

    auto mod_gain = [&](uint32_t unit, bool is_top) -> float {
        if (mod_level <= 0.002f)
            return 1.0f;
        const float n    = FieldEval(shimmer, unit, t_ms, -1.0f);
        const float tex  = (n - 0.5f) * 0.76f * mod_level;
        const float tilt = (is_top ? mod_wave : -mod_wave) * 0.35f;
        return std::clamp(1.0f - 0.42f * mod_level + tex + tilt, 0.20f, 1.0f);
    };

    const float   g_top       = mod_gain(0u, true);
    const uint8_t active_page = pager.ActivePage();

    if (active_page == kPageVar || active_page == kPageRnd) {
        /* B1: 2-page indicator (Page 1 = Top LED in VaR color, Bottom off). */
        hw.leds.SetButton(kButtonB1, LedPanel::ButtonLed::Top,
                          LedPanel::Scale(paradox_palette::kVarColor, g_top));
        hw.leds.SetButton(kButtonB1, LedPanel::ButtonLed::Bottom, kLedOff);

        /* B2: 2-layer indicator (Top = VaR, Bottom = RnD; one LED at a time). */
        if (active_page == kPageVar) {
            const float g_b2 = mod_gain(2u, true);
            hw.leds.SetButton(kButtonB2, LedPanel::ButtonLed::Top,
                              LedPanel::Scale(paradox_palette::kVarColor, g_b2));
            hw.leds.SetButton(kButtonB2, LedPanel::ButtonLed::Bottom, kLedOff);
        } else {
            const float g_b2 = mod_gain(3u, false);
            hw.leds.SetButton(kButtonB2, LedPanel::ButtonLed::Top, kLedOff);
            hw.leds.SetButton(
                kButtonB2, LedPanel::ButtonLed::Bottom,
                LedPanel::Scale(paradox_palette::kPageRndIndicator, g_b2));
        }
    } else {
        /* Page 2 ("here?"): B1 Bottom = Electric Violet, B2 off. */
        hw.leds.SetButton(kButtonB1, LedPanel::ButtonLed::Top, kLedOff);
        hw.leds.SetButton(kButtonB1, LedPanel::ButtonLed::Bottom,
                          paradox_palette::kPageReverbIndicator);
        hw.leds.SetButtonPair(kButtonB2, kLedOff);
    }

    /* B3 stays dark in Performance Mode. */
    hw.leds.SetButtonPair(kButtonB3, kLedOff);
}

int main() {
    hw.Init();
    locks.Init();
    paradox_dsp::Init(hw.SampleRate());

    /* Page & Latch indicator colors:
     *   kPageVar    -> Deep Turquoise-Cyan
     *   kPageRnd    -> Burnt Vermilion
     *   kPageReverb -> Electric Violet
     */
    pager.SetPageColor(kPageVar, paradox_palette::kPageVarIndicator);
    pager.SetPageColor(kPageRnd, paradox_palette::kPageRndIndicator);
    pager.SetPageColor(kPageReverb, paradox_palette::kPageReverbIndicator);

    /* HostLink panel metadata & fast mirror/edit path for
     * hermeticmodular.com/program. */
    host.Jacks(j_in_l, j_in_r, j_cv_a, j_cv_p, j_cv_rm, j_cv_fm, j_cv_m,
               j_cv_del, j_out_l, j_out_r)
        .Buttons(host_btn_b1, host_btn_b2, preset_button)
        .Fast(pager, settings, who_seeds);

    /* Attach all surfaces and pages to ControlLoop before BootLoad(). */
    loop.Use(pager)
        .Use(locks)
        .Use(settings)
        .Use(cv_matrix)
        .Use(host)
        .Use(page_var)
        .Use(page_rnd)
        .Use(page_reverb)
        .OnPoll(PollB3PresetMode)
        .OnFrame(UpdateParams)
        .OnRender(RenderPresetUi);

    /* Read physical pot positions for initial catch arming. */
    float init_phys[kNumPots] = {};
    for (uint8_t p = 0; p < kNumPots; ++p)
        init_phys[p] = hw.pots[p].Value();

    /* CV Routing: 6 CV jacks modulate the 6 "who is" VaR parameters. */
    cv_matrix.Jack(0).To(p1_a_var);
    cv_matrix.Jack(1).To(p1_p_var);
    cv_matrix.Jack(2).To(p1_rm_var);
    cv_matrix.Jack(3).To(p1_fm_var);
    cv_matrix.Jack(4).To(p1_m_var);
    cv_matrix.Jack(5).To(p1_del_var);

    /* Settings UI opt-in (keeps standard Settings preset gesture alongside B3).
     */
    settings.UseBrightness();
    settings_preset_ui = &settings.UsePresets(presets);

    /* Presets management: knobs + locks + settings + (bs1, bs2) seeds + names.
     */
    presets.Manage(pager);
    presets.Manage(locks);
    presets.Manage(settings);
    presets.Manage(who_seeds);
    PresetName &preset_name = presets.UseNames();
    presets.Init();

    /* Initialize dedicated 2-sector ping-pong store for last active slot. */
    last_slot_store.Init(PresetFlashOps(&hw.seed.qspi), kLastSlotFlashBase,
                         kPresetSectorSize, 1u);

    /* Option A: Seed any empty or schema-mismatched QSPI slots with the 16
     * default factory presets so all 16 appear named in HostLink immediately.
     */
    pager.SetStored(kPageReverb, kPotMiddleRight, 0.0f, init_phys);
    for (uint8_t slot = 0u; slot < kNumPresetSlots; ++slot) {
        if (!presets.HasValid(slot)) {
            ApplyFactorySnapshot(slot, init_phys);
            preset_name.Set(paradox_dsp::kFactorySnapshots[slot].name);

            hw.leds.Clear();
            DrawSlotSegment(slot, paradox_palette::kPresetLoadColor);
            hw.leds.Show();

            presets.Save(slot);
        }
    }

    /* Seed Slot 0 factory defaults before BootLoad() so HostLink captures
     * Slot 0 as the factory default state, then restore the last active slot
     * from before power-off (defaulting to Slot 0 on first boot). */
    ApplyFactorySnapshot(0u, init_phys);
    preset_name.Set(paradox_dsp::kFactorySnapshots[0].name);
    presets.BootLoad();

    uint8_t        boot_slot = 0u;
    LastSlotRecord rec       = {};
    if (last_slot_store.Load(0u, rec) && rec.tag == kLastSlotTag &&
        rec.slot < kNumPresetSlots) {
        boot_slot = rec.slot;
    }
    if (boot_slot != 0u && presets.HasValid(boot_slot)) {
        presets.Load(boot_slot);
    }
    host.BootSlot(boot_slot);
    pager.LockPage(pager.ActivePage(), init_phys);
    current_preset_slot   = boot_slot;
    persisted_preset_slot = boot_slot;

    /* Run one control frame before starting audio so ControlLoop wires every
     * VirtualKnob to pager storage and pushes the restored boot_slot into the
     * DSP, then snap delay/mix smoothers immediately to avoid a boot transient.
     */
    loop.Tick();
    paradox_dsp::UpdateControlRate(true);
    hw.StartAudio(paradox_dsp::Process);

    for (;;)
        loop.Tick();
}
