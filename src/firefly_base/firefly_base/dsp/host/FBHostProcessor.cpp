#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>
#include <firefly_base/base/state/proc/FBAccParamState.hpp>
#include <firefly_base/base/state/proc/FBVoiceAccParamState.hpp>
#include <firefly_base/base/state/proc/FBGlobalAccParamState.hpp>
#include <firefly_base/base/state/proc/FBProcStateContainer.hpp>
#include <firefly_base/base/state/exchange/FBModuleExchangeState.hpp>
#include <firefly_base/base/state/exchange/FBExchangeStateContainer.hpp>

#include <firefly_base/dsp/voice/FBVoiceManager.hpp>
#include <firefly_base/dsp/plug/FBPlugProcessor.hpp>
#include <firefly_base/dsp/shared/FBBasicLPFilter.hpp>
#include <firefly_base/dsp/host/FBHostProcessor.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/dsp/host/FBSmoothingProcessor.hpp>
#include <firefly_base/dsp/buffer/FBHostToPlugProcessor.hpp>
#include <firefly_base/dsp/buffer/FBPlugToHostProcessor.hpp>

#include <juce_audio_basics/juce_audio_basics.h>
#include <chrono>
#include <utility>

FBHostProcessor::
~FBHostProcessor() {}

FBHostProcessor::
FBHostProcessor(FBHostContext* hostContext):
_hostContext(hostContext),
_sampleRate(hostContext->SampleRate()),
_topo(hostContext->Topo()),
_procState(hostContext->ProcState()),
_exchangeState(hostContext->ExchangeToGUIState()),
_plug(hostContext->MakePlugProcessor()),
_voiceManager(std::make_unique<FBVoiceManager>(hostContext->ProcState())),
_hostToPlug(std::make_unique<FBHostToPlugProcessor>()),
_plugToHost(std::make_unique<FBPlugToHostProcessor>(_voiceManager.get())),
_smoothing(std::make_unique<FBSmoothingProcessor>(_voiceManager.get(), static_cast<int>(hostContext->ProcState()->Params().size())))
{
  _noteMatrix.SetKey(60.0f / 127.0f);
  _plugOut.procState = _procState;
  _plugIn.procState = _procState;
  _plugIn.sampleRate = _sampleRate;
  _plugIn.voiceManager = _voiceManager.get();
  _plugIn.mainAudio = &_firstRound.mainAudio;
  _plugIn.sidechainAudio = &_firstRound.sidechainAudio;
  _plugIn.noteEvents = &_firstRound.noteEvents;
  _plugIn.anyNoteIsOn = &_firstRound.anyNoteIsOn;
  _plugIn.noteMatrixRaw = &_firstRound.noteMatrixRaw;
  _plug->AllocOnDemandBuffers(_topo, _procState);
}

void
FBHostProcessor::UpdateNoteMatrix(FBNoteEvent const& event)
{
  int key = event.note.key;
  bool validKey = 0 <= key && key <= 127;
  if (!validKey && event.on)
    return;

  _anyNoteIsOn = false;
  if (!validKey)
  {
    // CLAP wildcard note-off (key -1) releases all keys.
    _noteOn.fill(false);
    _noteVelo.fill(0.0f);
  }
  else
  {
    _noteVelo[key] = 0.0f;
    _noteOn[key] = event.on;
  }
  if (event.on)
  {
    _noteVelo[key] = event.velo;
    _noteMatrix.entries[(int)FBNoteMatrixEntry::LastVelo] = event.velo;
    _noteMatrix.entries[(int)FBNoteMatrixEntry::LastKey] = (float)key / 127.0f;
  }
  _noteMatrix.entries[(int)FBNoteMatrixEntry::LowVeloVelo] = 1.0f;
  _noteMatrix.entries[(int)FBNoteMatrixEntry::HighVeloVelo] = 0.0f;
  _noteMatrix.entries[(int)FBNoteMatrixEntry::LowKeyKey] = 1.0f;
  _noteMatrix.entries[(int)FBNoteMatrixEntry::HighKeyKey] = 0.0f;
  for (int i = 0; i < 128; i++)
    if (_noteOn[i])
    {
      _anyNoteIsOn = true;
      if (i / 127.0f < _noteMatrix.entries[(int)FBNoteMatrixEntry::LowKeyKey])
      {
        _noteMatrix.entries[(int)FBNoteMatrixEntry::LowKeyKey] = i / 127.0f;
        _noteMatrix.entries[(int)FBNoteMatrixEntry::LowKeyVelo] = _noteVelo[i];
      }
      if (i / 127.0f > _noteMatrix.entries[(int)FBNoteMatrixEntry::HighKeyKey])
      {
        _noteMatrix.entries[(int)FBNoteMatrixEntry::HighKeyKey] = i / 127.0f;
        _noteMatrix.entries[(int)FBNoteMatrixEntry::HighKeyVelo] = _noteVelo[i];
      }
      if (_noteVelo[i] < _noteMatrix.entries[(int)FBNoteMatrixEntry::LowVeloVelo])
      {
        _noteMatrix.entries[(int)FBNoteMatrixEntry::LowVeloKey] = i / 127.0f;
        _noteMatrix.entries[(int)FBNoteMatrixEntry::LowVeloVelo] = _noteVelo[i];
      }
      if (_noteVelo[i] > _noteMatrix.entries[(int)FBNoteMatrixEntry::HighVeloVelo])
      {
        _noteMatrix.entries[(int)FBNoteMatrixEntry::HighVeloKey] = i / 127.0f;
        _noteMatrix.entries[(int)FBNoteMatrixEntry::HighVeloVelo] = _noteVelo[i];
      }
    }
  if (!_anyNoteIsOn)
  {
    _noteMatrix.entries[(int)FBNoteMatrixEntry::LowKeyVelo] = _noteMatrix.entries[(int)FBNoteMatrixEntry::LastVelo];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::LowKeyKey] = (float)_noteMatrix.entries[(int)FBNoteMatrixEntry::LastKey];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::HighKeyVelo] = _noteMatrix.entries[(int)FBNoteMatrixEntry::LastVelo];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::HighKeyKey] = (float)_noteMatrix.entries[(int)FBNoteMatrixEntry::LastKey];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::LowVeloVelo] = _noteMatrix.entries[(int)FBNoteMatrixEntry::LastVelo];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::LowVeloKey] = (float)_noteMatrix.entries[(int)FBNoteMatrixEntry::LastKey];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::HighVeloVelo] = _noteMatrix.entries[(int)FBNoteMatrixEntry::LastVelo];
    _noteMatrix.entries[(int)FBNoteMatrixEntry::HighVeloKey] = (float)_noteMatrix.entries[(int)FBNoteMatrixEntry::LastKey];
  }
}

void 
FBHostProcessor::ProcessHost(
  FBHostInputBlock const& input, FBHostOutputBlock& output)
{
  juce::ScopedNoDenormals noDenormals;

  auto processBeginTime = std::chrono::high_resolution_clock::now();

  _plugIn.bpm = input.bpm;
  _plugIn.audioClips = &_hostContext->GetDSPAudioClips();
  _plugIn.prevRoundCpuUsage = _prevRoundCpuUsage;
  _plugIn.projectTimeSamples = input.projectTimeSamples;

  _hostContext->PullProcStateFromGUI();
  _hostContext->PullDSPAudioClipsFromGUI();

  for (auto const& be : input.blockAuto)
    _procState->Params()[be.param].Value(be.normalized);

  // Must be AFTER setting block automation value to parameter state!
  _plug->AllocOnDemandBuffers(_topo, _procState);

  FBProcessSettings processSettings = {};
  _plug->GetCurrentProcessSettings(processSettings);
  _procState->SetSmoothingCoeffs(processSettings.smoothingSamples);

  for (int m = 0; m < _topo->modules.size(); m++)
  {
    auto const& indices = _topo->modules[m].topoIndices;
    auto const& static_ = _topo->static_->modules[indices.index];
    if (!static_.voice)
    {
      if (_exchangeState->Modules()[m] != nullptr)
        _exchangeState->Modules()[m]->Global()->boolIsActive = 0;
    }
    else
    {
      if (_exchangeState->Modules()[m] != nullptr)
        for (int v = 0; v < FBMaxVoices; v++)
          _exchangeState->Modules()[m]->Voice()[v]->boolIsActive = 0;
    }
  }

  FBFixedInputBlock* fixedIn;
  _hostToPlug->BufferFromHost(input);
  while ((fixedIn = _hostToPlug->ProcessToPlug()) != nullptr)
  {
    _plugIn.mainAudio = &fixedIn->mainAudio;
    _plugIn.sidechainAudio = &fixedIn->sidechainAudio;
    _plugIn.noteEvents = &fixedIn->noteEvents;
    _plugIn.anyNoteIsOn = &fixedIn->anyNoteIsOn;
    _plugIn.noteMatrixRaw = &fixedIn->noteMatrixRaw;
    _plugIn.lastKeyRawLastSamplePrevRound = _lastKeyRawLastSamplePrevRound;
    _plugIn.anyNoteWasOnLastSamplePrevRound = _anyNoteWasOnLastSamplePrevRound;
    
    // update key matrix
    int n1 = 0;
    for (int s = 0; s < FBFixedBlockSamples; s++)
    {
      for (; n1 < fixedIn->noteEvents.size() && (fixedIn->noteEvents)[n1].pos == s; n1++)
      {
        UpdateNoteMatrix((fixedIn->noteEvents)[n1]);
        if ((fixedIn->noteEvents)[n1].on)
          _anyNoteEverReceived = true;
      }
      fixedIn->anyNoteIsOn[s] = _anyNoteIsOn;
      for (int nme = 0; nme < (int)FBNoteMatrixEntry::Count; nme++)
        fixedIn->noteMatrixRaw.entries[nme].Set(s, _noteMatrix.entries[nme]);
    }

    // Remember which voices existed before leasing, so we can tell
    // which ones were started in this block.
    std::array<std::uint64_t, FBMaxVoices> voiceNumsBeforeLease = {};
    for (int v = 0; v < FBMaxVoices; v++)
      voiceNumsBeforeLease[v] = _voiceManager->Voices()[v].num;

    // Aquire new voices, set voice offsetInBlock to possibly nonzero.
    // LeaseVoices MUST be done before processing the pre-voice section
    // because pre-voice needs access to all active voices even if they just
    // started. This is so the plug can apply global modulators to per-voice
    // params. This also means snapshot of on-note values of modulators
    // CANNOT be done during voice activation, since then global mods have not run yet.
    // Bookkeeping is done by the plug itself. So much for clean separation of base/plug.
    // But whatever, just glad i found it. Delayed-by-1-block errors are hard.
    // Also it's a good thing we updated the global note matrix already,
    // since portamento needs the very last last-key (1 sample before voice start).
    _plug->LeaseVoices(_plugIn);

    // Release voices, including ones started in this block. For those, only
    // note-offs that come after the voice's own note-on count, so a note-off
    // for the previous note on the same key does not kill the new voice.
    std::array<int, FBMaxVoices> voiceOffPositions = {};
    voiceOffPositions.fill(-1);
    auto const& noteEvents = *_plugIn.noteEvents;
    for (int v : _voiceManager->ActiveAndReturnedVoices())
    {
      auto const& voice = _voiceManager->Voices()[v];
      int firstCandidate = 0;
      if (voice.num != voiceNumsBeforeLease[v])
      {
        firstCandidate = (int)noteEvents.size();
        for (int n = 0; n < noteEvents.size(); n++)
          if (noteEvents[n].on && noteEvents[n].pos == voice.event.pos && noteEvents[n].note == voice.event.note)
          {
            firstCandidate = n + 1;
            break;
          }
      }
      for (int n = firstCandidate; n < noteEvents.size(); n++)
        if (!noteEvents[n].on && noteEvents[n].note.Matches(voice.event.note))
        {
          voiceOffPositions[v] = noteEvents[n].pos;
          break;
        }
    }

    _smoothing->ProcessSmoothing(*fixedIn, _plugOut, processSettings.smoothingSamples);
    _plug->ProcessPreVoice(_plugIn);

    // process active voices including newly acquired AND newly released
    for (int v: _plugIn.voiceManager->ActiveAndReturnedVoices())
      _plug->ProcessVoice(_plugIn, v, voiceOffPositions[v]);

    // Voice offsetInBlock is 0 for the rest of the voice lifetime.
    for (int v: _voiceManager->ActiveAndReturnedVoices())
      _voiceManager->_voices[v].offsetInBlock = 0;

    _plug->ProcessPostVoice(_plugIn, _plugOut);
    _plugToHost->BufferFromPlug(_plugOut.audio);
    _plugIn.projectTimeSamples += FBFixedBlockSamples;

    _anyNoteWasOnLastSamplePrevRound = _anyNoteIsOn;
    if(_anyNoteEverReceived)
      _lastKeyRawLastSamplePrevRound = _noteMatrix.entries[(int)FBNoteMatrixEntry::LastKey];
  }
  _plugToHost->ProcessToHost(output);

  for (auto const& entry : _plugOut.outputParamsNormalized)
    output.outputParams.push_back({ entry.first, entry.second });

  _exchangeState->Host()->bpm = input.bpm;
  _exchangeState->Host()->sampleRate = _sampleRate;
  FBNoteMatrixInitScalarFromArrayLast(_exchangeState->Host()->noteMatrix, *_plugIn.noteMatrixRaw);

  for (int v = 0; v < FBMaxVoices; v++)
    _exchangeState->Voices()[v] = _voiceManager->Voices()[v];

  for (int i = 0; i < _procState->Params().size(); i++)
    if (!_procState->Params()[i].IsAcc())
    {
      if (!_procState->Params()[i].IsVoice())
        *_exchangeState->Params()[i].Global() =
        _procState->Params()[i].GlobalBlock().Value();
      else
        for (int v: _voiceManager->ActiveAndReturnedVoices())
          _exchangeState->Params()[i].Voice()[v] =
          _procState->Params()[i].VoiceBlock().Voice()[v];
    }

  auto processEndTime = std::chrono::high_resolution_clock::now();
  auto processDuration = std::chrono::duration_cast<std::chrono::microseconds>(processEndTime - processBeginTime);
  float durationSeconds = processDuration.count() / (1000.0f * 1000.0f);
  float windowTimeSeconds = input.sampleCount / _sampleRate;
  if (windowTimeSeconds > 0.0f)
    _prevRoundCpuUsage = durationSeconds / windowTimeSeconds;
}