#pragma once

#include <firefly_synth/dsp/shared/FFDelayLine.hpp>
#include <firefly_synth/dsp/shared/FFBasicHPFilter.hpp>
#include <firefly_synth/dsp/shared/FFMarsagliaPRNG.hpp>
#include <firefly_synth/dsp/shared/FFParkMillerPRNG.hpp>
#include <firefly_synth/dsp/shared/FFPhaseGenerator.hpp>
#include <firefly_synth/dsp/shared/FFStateVariableFilter.hpp>
#include <firefly_synth/modules/osci/FFOsciTopo.hpp>
#include <firefly_synth/modules/osci/FFOsciStateVoiceStart.hpp>
#include <firefly_synth/modules/osci/FFOsciPhaseGenerator.hpp>
#include <firefly_synth/modules/osci_mod/FFOsciModTopo.hpp>
#include <firefly_synth/modules/osci_mod/FFOsciModState.hpp>

#include <firefly_base/base/shared/FBUtility.hpp>
#include <juce_dsp/juce_dsp.h>
#include <array>

class FBAccParamState;
struct FBModuleProcState;
struct FFOsciExchangeState;

inline float constexpr FFOsciStringMinFreq = 8.0f;

inline int
OsciModStartSlot(int osciSlot)
{
  switch (osciSlot)
  {
  case 0: return -1;
  case 1: return 0;
  case 2: return 1;
  case 3: return 3;
  default: FB_ASSERT(false); return -1;
  }
}

struct FFOsciStringUniVoiceState final
{
  float lastDraw = 0.0f;
  float prevDelayVal = 0.f;
  float phaseTowardsX = 0.0f;
  float refRatePhase = 0.0f;
  int colorFilterPosition = 0;

  FFParkMillerPRNG xPrng = {};
  FFBasicHPFilter dcFilter = {};
  FFDelayLine<1> delayLine = {};
  FFParkMillerPRNG uniformPrng = {};
  FFScalarPhaseGenerator phaseGen = {};
  FFMarsagliaPRNG<true> normalPrng = {};
  FBSArray<float, FFOsciStringMaxPoles> colorFilterBuffer = {};
};

class FFOsciProcessor final
{
  bool _keyTrack = {};
  FFOsciType _type = {};
  int _uniCount = {};
  int _oversampleTimes = {};
  float _uniOffsetPlain = {};
  float _uniRandomPlain = {};

  bool _audioInLPOn = {};
  bool _audioInHPOn = {};
  FFOsciAudioInSource _audioInSource = {};

  bool _sampleLPOn = {};
  bool _sampleHPOn = {};

  int _stringSeed = {};
  int _stringPoles = {};
  bool _stringLPOn = {};
  bool _stringHPOn = {};
  FFOsciStringMode _stringMode = {};

  FFOsciFMMode _fmMode = {};
  float _fmRatioRatio12 = {};
  float _fmRatioRatio23 = {};
  FFOsciFMRatioMode _fmRatioMode = {};

  float _waveDSFOver = {};
  float _waveDSFBWPlain = {};
  float _waveDSFDistance = {};
  FFOsciWaveDSFMode _waveDSFMode = {};
  FFOsciWaveHSMode _waveHSMode = {};
  std::array<FFOsciWavePWMode, FFOsciWavePWCount> _wavePWMode = {};
  std::array<FFOsciWaveBasicMode, FFOsciWaveBasicCount> _waveBasicMode = {};

  FFOsciVoiceStartParamState<float> _voiceStartSnapshotNorm = {};

  bool _graph = {};
  int _graphPosition = {};
  float _graphStVarFilterFreqMultiplier = {};
  FFTrackingPhaseGenerator _graphPhaseGen = {};
  bool _firstProcess = true;

  bool _modMatrixExpoFM = false;
  std::array<bool, FFOsciCount - 1> _modSourceFMOn = {};
  std::array<int, FFOsciCount - 1> _modSourceUniCount = {};
  std::array<FFOsciModAMMode, FFOsciCount - 1> _modSourceAMMode = {};

  juce::dsp::Oversampling<float> _oversampler;
  juce::dsp::AudioBlock<float> _oversampledBlock = {};
  juce::dsp::AudioBlock<float> _downsampledBlock = {};
  std::array<float*, FFOsciUniMaxCount> _downsampledChannelPtrs = {};

  std::array<int, FFOsciUniMaxCount> _samplerSamplesUsed = {};
  std::array<juce::LagrangeInterpolator, FFOsciUniMaxCount> _samplerInterpolators = {};

  FFStateVariableFilter<1> _audioInLPFilter = {};
  FFStateVariableFilter<1> _audioInHPFilter = {};

  FFStateVariableFilter<FFOsciUniMaxCount> _sampleLPFilter = {};
  FFStateVariableFilter<FFOsciUniMaxCount> _sampleHPFilter = {};

  FFStateVariableFilter<FFOsciUniMaxCount> _stringLPFilter = {};
  FFStateVariableFilter<FFOsciUniMaxCount> _stringHPFilter = {};
  std::array<FFOsciStringUniVoiceState, FFOsciUniMaxCount> _stringUniState = {};

  FFParkMillerPRNG _unisonPrng = {};
  std::array<FFOsciWavePhaseGenerator, FFOsciUniMaxCount> _uniWavePhaseGens = {};
  FBSArray2<float, FFOsciUniMaxCount, FFOsciFMOperatorCount> _prevUniFMOutput = {};
  std::array<std::array<FFOsciFMPhaseGenerator, FFOsciUniMaxCount / FBSIMDFloatCount>, FFOsciFMOperatorCount> _uniFMPhaseGens = {};

  FBSArray<float, FFOsciUniMaxCount> _uniPosMHalfToHalf = {};
  FBSArray<float, FFOsciUniMaxCount> _uniPosAbsHalfToHalf = {};
  FBSArray2<float, FBFixedBlockSamples, FFOsciUniMaxCount> _uniOutput = {};

  float 
  StringDraw(
    int uniVoice);
  float 
  StringNext(
    int uniVoice,
    float sampleRate, float uniFreq,
    float excite, float colorNorm,
    float xNorm, float yNorm);

  void ProcessAudioIn(
    FBModuleProcState& state);
  void ProcessSample(
    FBModuleProcState& state,
    FBSArray<float, FFOsciFixedBlockOversamples> const& basePitchPlain,
    FBSArray<float, FFOsciFixedBlockOversamples> const& uniDetunePlain);
  void ProcessFM(
    FBModuleProcState& state,
    FBSArray<float, FFOsciFixedBlockOversamples> const& basePitchPlain,
    FBSArray<float, FFOsciFixedBlockOversamples> const& uniDetunePlain);
  void ProcessWave(
    FBModuleProcState& state,
    FBSArray<float, FFOsciFixedBlockOversamples> const& basePitchPlain,
    FBSArray<float, FFOsciFixedBlockOversamples> const& uniDetunePlain);
  void ProcessString(
    FBModuleProcState& state,
    float coarsePlain0, float finePlain0, float uniDetunePlain0,
    FBSArray<float, FFOsciFixedBlockOversamples> const& voiceBasePitch,
    FBSArray<float, FFOsciFixedBlockOversamples> const& basePitchPlain,
    FBSArray<float, FFOsciFixedBlockOversamples> const& uniDetunePlain);

  void BeginVoiceAudioIn(FBModuleProcState& state);
  void BeginVoiceSample(FBModuleProcState& state, bool graph);
  void BeginVoiceString(FBModuleProcState& state, bool graph);
  void BeginVoiceFM(FBModuleProcState& state, FBSArray<float, FFOsciUniMaxCount> const& uniPhaseInit);
  void BeginVoiceWave(FBModuleProcState& state, FBSArray<float, FFOsciUniMaxCount> const& uniPhaseInit);

public:
  FFOsciProcessor();
  FB_NOCOPY_NOMOVE_NODEFCTOR(FFOsciProcessor);
  
  int Process(
    FBModuleProcState& state, 
    FFOsciExchangeState const* exchangeFromDSP,
    bool graph);
  void BeginVoice(
    FBModuleProcState& state,
    FFOsciExchangeState const* exchangeFromDSP,
    bool graph);
  void AllocOnDemandBuffers(
    FBRuntimeTopo const* topo, FBProcStateContainer* state,
    int moduleSlot, bool graph, float sampleRate);
  void ReleaseOnDemandBuffers(
    FBRuntimeTopo const* topo, FBProcStateContainer* state);
};