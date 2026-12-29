#include <firefly_synth/gui/FFPlugGUI.hpp>
#include <firefly_synth/shared/FFPlugTopo.hpp>
#include <firefly_synth/dsp/shared/FFModulate.hpp>
#include <firefly_synth/modules/osci/FFOsciGUI.hpp>
#include <firefly_synth/modules/osci/FFOsciTopo.hpp>
#include <firefly_synth/modules/osci_mod/FFOsciModGUI.hpp>
#include <firefly_synth/modules/gui_settings/FFGUISettingsTopo.hpp>

#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>
#include <firefly_base/gui/shared/FBPlugGUI.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/gui/controls/FBLabel.hpp>
#include <firefly_base/gui/controls/FBSlider.hpp>
#include <firefly_base/gui/controls/FBComboBox.hpp>
#include <firefly_base/gui/controls/FBToggleButton.hpp>
#include <firefly_base/gui/controls/FBParamDisplay.hpp>
#include <firefly_base/gui/components/FBTabComponent.hpp>
#include <firefly_base/gui/components/FBCardComponent.hpp>
#include <firefly_base/gui/components/FBGridComponent.hpp>
#include <firefly_base/gui/components/FBThemingComponent.hpp>
#include <firefly_base/gui/components/FBMarginComponent.hpp>
#include <firefly_base/gui/components/FBParamsDependentComponent.hpp>

#include <juce_dsp/juce_dsp.h>

using namespace juce;

FFOsciParamListener::
~FFOsciParamListener()
{
  _plugGUI->RemoveParamListener(this);
}

FFOsciParamListener::
FFOsciParamListener(FBPlugGUI* plugGUI):
_plugGUI(plugGUI)
{
  _plugGUI->AddParamListener(this);
}

void 
FFOsciParamListener::AudioParamChanged(
  int index, double /*normalized*/, bool /*changedFromUI*/)
{
  auto const& indices = _plugGUI->HostContext()->Topo()->audio.params[index].topoIndices;
  if (indices.module.index != (int)FFModuleType::Osci)
    return;
  if (indices.param.index == (int)FFOsciParam::EnvToGain)
    _plugGUI->RepaintSlidersForAudioParam({ { (int)FFModuleType::Osci, indices.module.slot }, { (int)FFOsciParam::Gain, 0 } });
  if (indices.param.index == (int)FFOsciParam::LFOToFine)
    _plugGUI->RepaintSlidersForAudioParam({ { (int)FFModuleType::Osci, indices.module.slot }, { (int)FFOsciParam::Fine, 0 } });
}

bool
FFOsciAdjustParamModulationGUIBounds(
  FBHostContext const* ctx, int index, float& currentMinNorm, float& currentMaxNorm)
{
  auto const& rtParam = ctx->Topo()->audio.params[index];
  int staticIndex = ctx->Topo()->modules[rtParam.runtimeModuleIndex].topoIndices.index;
  if (staticIndex != (int)FFModuleType::Osci)
    return false;

  if (rtParam.topoIndices.param.index == (int)FFOsciParam::Gain)
  {
    double modAmount = ctx->GetAudioParamNormalized({ { (int)FFModuleType::Osci, rtParam.topoIndices.module.slot }, { (int)FFOsciParam::EnvToGain, 0 } });
    FFApplyGUIModulationBounds(FFModulationOpType::UPMul, 0.0f, 1.0f, (float)modAmount, currentMinNorm, currentMaxNorm);
    return true;
  }

  if (rtParam.topoIndices.param.index == (int)FFOsciParam::Fine)
  {
    double modAmount = ctx->GetAudioParamNormalized({ { (int)FFModuleType::Osci, rtParam.topoIndices.module.slot }, { (int)FFOsciParam::LFOToFine, 0 } });
    FFApplyGUIModulationBounds(FFModulationOpType::BPStack, 0.0f, 1.0f, (float)modAmount, currentMinNorm, currentMaxNorm);
    return true;
  }

  return false;
}

static Component*
MakeOsciSectionMain(FBPlugGUI* plugGUI, int moduleSlot)
{
  auto topo = plugGUI->HostContext()->Topo();
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, -1, -1, std::vector<int> { 1, 1 }, std::vector<int> { 0, 0, 1, 0, 1, 0, 0, 0, 0 });
  auto type = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Type, 0 } });
  grid->Add(0, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Type", FBLabelAlign::Left, FBLabelColors::PrimaryForegroundAlternateBackground));
  grid->Add(1, 0, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, type));
  auto pan = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Pan, 0 } });
  grid->Add(0, 1, plugGUI->StoreComponent<FBParamLabel>(plugGUI, pan));
  grid->Add(0, 2, plugGUI->StoreComponent<FBParamSlider>(plugGUI, pan, Slider::SliderStyle::LinearHorizontal));
  auto gain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Gain, 0 } });
  grid->Add(0, 3, plugGUI->StoreComponent<FBParamLabel>(plugGUI, gain));
  grid->Add(0, 4, plugGUI->StoreComponent<FBParamSlider>(plugGUI, gain, Slider::SliderStyle::LinearHorizontal));
  auto envToGain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::EnvToGain, 0 } });
  grid->Add(0, 5, plugGUI->StoreComponent<FBParamLabel>(plugGUI, envToGain));
  grid->Add(0, 6, plugGUI->StoreComponent<FBParamSlider>(plugGUI, envToGain, Slider::SliderStyle::RotaryVerticalDrag));
  auto phase = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Phase, 0 } });
  grid->Add(0, 7, plugGUI->StoreComponent<FBParamLabel>(plugGUI, phase));
  grid->Add(0, 8, plugGUI->StoreComponent<FBParamSlider>(plugGUI, phase, Slider::SliderStyle::RotaryVerticalDrag));
  auto coarse = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Coarse, 0 } });
  grid->Add(1, 1, plugGUI->StoreComponent<FBParamLabel>(plugGUI, coarse));
  grid->Add(1, 2, plugGUI->StoreComponent<FBParamSlider>(plugGUI, coarse, Slider::SliderStyle::LinearHorizontal));
  auto fine = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Fine, 0 } });
  grid->Add(1, 3, plugGUI->StoreComponent<FBParamLabel>(plugGUI, fine));
  grid->Add(1, 4, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fine, Slider::SliderStyle::LinearHorizontal));
  auto lfoToFine = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::LFOToFine, 0 } });
  grid->Add(1, 5, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lfoToFine));
  grid->Add(1, 6, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lfoToFine, Slider::SliderStyle::RotaryVerticalDrag));
  auto keyTrack = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::KeyTrack, 0 } });
  grid->Add(1, 7, plugGUI->StoreComponent<FBParamLabel>(plugGUI, keyTrack));
  grid->Add(1, 8, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, keyTrack));
  auto card = plugGUI->StoreComponent<FBCardComponent>(plugGUI, grid);
  return plugGUI->StoreComponent<FBHeaderCardComponent>(plugGUI, std::string("OSC ") + std::to_string(moduleSlot + 1), true, card);
}

static Component*
MakeOsciSectionUni(FBPlugGUI* plugGUI, int moduleSlot)
{
  auto topo = plugGUI->HostContext()->Topo();
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 1, 1 }, std::vector<int> { 0, 0, 0, 0, 0, 0 });
  auto count = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::UniCount, 0 } });
  grid->Add(0, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Unison", FBLabelAlign::Left, FBLabelColors::PrimaryForegroundAlternateBackground));
  grid->Add(0, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, count, Slider::SliderStyle::RotaryVerticalDrag));
  auto detune = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::UniDetune, 0 } });
  grid->Add(0, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, detune));
  grid->Add(0, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, detune, Slider::SliderStyle::RotaryVerticalDrag));
  auto spread = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::UniSpread, 0 } });
  grid->Add(1, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, spread));
  grid->Add(1, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, spread, Slider::SliderStyle::RotaryVerticalDrag));
  auto blend = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::UniBlend, 0 } });
  grid->Add(1, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, blend));
  grid->Add(1, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, blend, Slider::SliderStyle::RotaryVerticalDrag));
  auto offset = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::UniOffset, 0 } });
  grid->Add(0, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, offset));
  grid->Add(0, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, offset, Slider::SliderStyle::RotaryVerticalDrag));
  auto random = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::UniRandom, 0 } });
  grid->Add(1, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, random));
  grid->Add(1, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, random, Slider::SliderStyle::RotaryVerticalDrag));
  auto card = plugGUI->StoreComponent<FBCardComponent>(plugGUI, grid);
  return plugGUI->StoreComponent<FBHeaderCardComponent>(plugGUI, "UNISON", true, card);
}

static Component*
MakeOsciSectionWave(FBPlugGUI* plugGUI, int moduleSlot)
{
  int rowCount = FFOsciWaveBasicCount + FFOsciWavePWCount + 2;
  auto topo = plugGUI->HostContext()->Topo();
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int>(rowCount, 0), std::vector<int> { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 });
  grid->SetFixedRowHeight(FBDetailRowHeight);
  for (int i = 0; i < FFOsciWaveBasicCount; i++)
  {
    auto mode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveBasicMode, i } });
    grid->Add(i, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, mode));
    grid->Add(i, 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, mode));
    auto gain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveBasicGain, i } });
    grid->Add(i, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, gain));
    grid->Add(i, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, gain, Slider::SliderStyle::LinearHorizontal));
  }
  for (int i = 0; i < FFOsciWavePWCount; i++)
  {
    int offset = FFOsciWaveBasicCount;
    auto mode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WavePWMode, i } });
    grid->Add(i + offset, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, mode));
    grid->Add(i + offset, 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, mode));
    auto gain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WavePWGain, i } });
    grid->Add(i + offset, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, gain));
    grid->Add(i + offset, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, gain, Slider::SliderStyle::LinearHorizontal));
    auto pw = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WavePWPW, i } });
    grid->Add(i + offset, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, pw));
    grid->Add(i + offset, 5, 1, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, pw, Slider::SliderStyle::LinearHorizontal));
  }
  {
    int offset = FFOsciWaveBasicCount + FFOsciWavePWCount;
    auto mode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveHSMode, 0 } });
    grid->Add(offset, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, mode));
    grid->Add(offset, 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, mode));
    auto gain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveHSGain, 0 } });
    grid->Add(offset, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, gain));
    grid->Add(offset, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, gain, Slider::SliderStyle::LinearHorizontal));
    auto pitch = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveHSPitch, 0 } });
    grid->Add(offset, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, pitch));
    grid->Add(offset, 5, 1, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, pitch, Slider::SliderStyle::LinearHorizontal));
  }
  {
    int offset = FFOsciWaveBasicCount + FFOsciWavePWCount + 1;
    auto mode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveDSFMode, 0  } });
    grid->Add(offset, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, mode));
    grid->Add(offset, 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, mode));
    auto gain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveDSFGain, 0 } });
    grid->Add(offset, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, gain));
    grid->Add(offset, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, gain, Slider::SliderStyle::LinearHorizontal));
    auto over = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveDSFOver, 0 } });
    grid->Add(offset, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, over));
    grid->Add(offset, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, over, Slider::SliderStyle::RotaryVerticalDrag));
    auto bw = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveDSFBW, 0 } });
    grid->Add(offset, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, bw));
    grid->Add(offset, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, bw, Slider::SliderStyle::RotaryVerticalDrag));
    auto distance = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveDSFDistance, 0 } });
    grid->Add(offset, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, distance));
    grid->Add(offset, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, distance, Slider::SliderStyle::RotaryVerticalDrag));
    auto decay = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::WaveDSFDecay, 0 } });
    grid->Add(offset, 8, plugGUI->StoreComponent<FBParamLabel>(plugGUI, decay));
    grid->Add(offset, 9, plugGUI->StoreComponent<FBParamSlider>(plugGUI, decay, Slider::SliderStyle::RotaryVerticalDrag));
  }
  for (int i = 0; i < rowCount; i += 2)
    grid->MarkSection({ { i, 0 }, { 1, 10 } }, FBGridSectionMark::AlternateBackground);

  FBParamsDependencies dependencies = {};
  FBTopoIndices indices = { (int)FFModuleType::Osci, moduleSlot };
  dependencies.visible.audio.WhenSimple({ (int)FFOsciParam::Type }, [](auto const& vs) { return vs[0] == (int)FFOsciType::Off || vs[0] == (int)FFOsciType::Wave; });
  return plugGUI->StoreComponent<FBParamsDependentComponent>(plugGUI, grid, 0, indices, dependencies);
}

static Component*
MakeOsciSectionFM(FBPlugGUI* plugGUI, int moduleSlot)
{
  auto topo = plugGUI->HostContext()->Topo();
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 0, 0, 0, 0 }, std::vector<int> { 0, 1, 1, 1 });
  grid->SetFixedRowHeight(FBDetailRowHeight);

  auto fmMode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMMode, 0 } });
  grid->Add(0, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, fmMode, true));
  grid->Add(0, 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, fmMode));
  auto fmRatioMode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMRatioMode, 0 } });
  grid->Add(0, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, fmRatioMode));
  grid->Add(0, 3, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, fmRatioMode));

  auto fmRatioRatio0 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMRatioRatio, 0 } });
  for (int i = 0; i < 2; i++)
  {
    grid->Add(1, i * 2, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, fmRatioRatio0->static_.slotFormatter(*topo->static_, moduleSlot, i)));
    auto fmRatioRatio = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMRatioRatio, i } });
    grid->Add(1, i * 2 + 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, fmRatioRatio));
    auto fmRatioFree = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMRatioFree, i } });
    grid->Add(1, i * 2 + 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmRatioFree, Slider::SliderStyle::LinearHorizontal));
  }

  grid->Add(2, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Index 1\U000021921/2/3"));
  auto fmIndex11 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 0 } });
  grid->Add(2, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex11, Slider::SliderStyle::LinearHorizontal));
  auto fmIndex12 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 1 } });
  grid->Add(2, 2, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex12, Slider::SliderStyle::LinearHorizontal));
  auto fmIndex13 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 2 } });
  grid->Add(2, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex13, Slider::SliderStyle::LinearHorizontal));

  grid->Add(3, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Index 2\U000021921/2/3"));
  auto fmIndex21 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 3 } });
  grid->Add(3, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex21, Slider::SliderStyle::LinearHorizontal));
  auto fmIndex22 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 4 } });
  grid->Add(3, 2, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex22, Slider::SliderStyle::LinearHorizontal));
  auto fmIndex23 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 5 } });
  grid->Add(3, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex23, Slider::SliderStyle::LinearHorizontal));

  grid->Add(4, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Index 3\U000021921/2/3"));
  auto fmIndex31 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 6 } });
  grid->Add(4, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex31, Slider::SliderStyle::LinearHorizontal));
  auto fmIndex32 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 7 } });
  grid->Add(4, 2, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex32, Slider::SliderStyle::LinearHorizontal));
  auto fmIndex33 = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::FMIndex, 8 } });
  grid->Add(4, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, fmIndex33, Slider::SliderStyle::LinearHorizontal));

  for (int i = 0; i < 5; i += 2)
    grid->MarkSection({ { i, 0 }, { 1, 4 } }, FBGridSectionMark::AlternateBackground);

  FBParamsDependencies dependencies = {};
  FBTopoIndices indices = { (int)FFModuleType::Osci, moduleSlot };
  dependencies.visible.audio.WhenSimple({ (int)FFOsciParam::Type }, [](auto const& vs) { return vs[0] == (int)FFOsciType::FM; });
  return plugGUI->StoreComponent<FBParamsDependentComponent>(plugGUI, grid, 0, indices, dependencies);
}

static Component*
MakeOsciSectionString(FBPlugGUI* plugGUI, int moduleSlot)
{
  auto topo = plugGUI->HostContext()->Topo();
  std::vector<int> columnSizes = { 0, 1, 0, 0, 0, 0, 0, 0 };
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 0, 0, 0, 0, 0 }, columnSizes);
  grid->SetFixedRowHeight(FBDetailRowHeight);

  auto excite = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringExcite, 0 } });
  grid->Add(0, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, excite));
  grid->Add(0, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, excite, Slider::SliderStyle::LinearHorizontal));
  auto mode = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringMode, 0 } });
  grid->Add(0, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, mode));
  grid->Add(0, 3, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, mode));
  auto seed = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringSeed, 0 } });
  grid->Add(0, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, seed));
  grid->Add(0, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, seed, Slider::SliderStyle::RotaryVerticalDrag));
  auto trackingKey = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringTrackingKey, 0 } });
  grid->Add(0, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, trackingKey));
  grid->Add(0, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, trackingKey, Slider::SliderStyle::RotaryVerticalDrag));

  auto color = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringColor, 0 } });
  grid->Add(1, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, color));
  grid->Add(1, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, color, Slider::SliderStyle::LinearHorizontal));
  auto x = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringX, 0 } });
  grid->Add(1, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, x));
  grid->Add(1, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, x, Slider::SliderStyle::RotaryVerticalDrag));
  auto y = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringY, 0 } });
  grid->Add(1, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, y));
  grid->Add(1, 5, plugGUI->StoreComponent<FBParamSlider>(plugGUI, y, Slider::SliderStyle::RotaryVerticalDrag));
  auto poles = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringPoles, 0 } });
  grid->Add(1, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, poles));
  grid->Add(1, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, poles, Slider::SliderStyle::RotaryVerticalDrag));

  auto lpFreq = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringLPFreq, 0 } });
  grid->Add(2, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpFreq));
  grid->Add(2, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpFreq, Slider::SliderStyle::LinearHorizontal));
  auto lpRes = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringLPRes, 0 } });
  grid->Add(2, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpRes));
  grid->Add(2, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpRes, Slider::SliderStyle::RotaryVerticalDrag));
  auto lpOn = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringLPOn, 0 } });
  grid->Add(2, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpOn));
  grid->Add(2, 5, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, lpOn));
  auto lpKTrk = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringLPKTrk, 0 } });
  grid->Add(2, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpKTrk));
  grid->Add(2, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpKTrk, Slider::SliderStyle::RotaryVerticalDrag));

  auto hpFreq = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringHPFreq, 0 } });
  grid->Add(3, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpFreq));
  grid->Add(3, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpFreq, Slider::SliderStyle::LinearHorizontal));
  auto hpRes = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringHPRes, 0 } });
  grid->Add(3, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpRes));
  grid->Add(3, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpRes, Slider::SliderStyle::RotaryVerticalDrag));
  auto hpOn = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringHPOn, 0 } });
  grid->Add(3, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpOn));
  grid->Add(3, 5, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, hpOn));
  auto hpKTrk = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringHPKTrk, 0 } });
  grid->Add(3, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpKTrk));
  grid->Add(3, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpKTrk, Slider::SliderStyle::RotaryVerticalDrag));

  auto damp = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringDamp, 0 } });
  grid->Add(4, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, damp));
  grid->Add(4, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, damp, Slider::SliderStyle::LinearHorizontal));
  auto dampKTrk = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringDampKTrk, 0 } });
  grid->Add(4, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, dampKTrk));
  grid->Add(4, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, dampKTrk, Slider::SliderStyle::RotaryVerticalDrag));

  auto feedback = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringFeedback, 0 } });
  grid->Add(5, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, feedback));
  grid->Add(5, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, feedback, Slider::SliderStyle::LinearHorizontal));
  auto feedbackKTrk = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::StringFeedbackKTrk, 0 } });
  grid->Add(5, 6, plugGUI->StoreComponent<FBParamLabel>(plugGUI, feedbackKTrk));
  grid->Add(5, 7, plugGUI->StoreComponent<FBParamSlider>(plugGUI, feedbackKTrk, Slider::SliderStyle::RotaryVerticalDrag));

  for (int i = 0; i < 6; i += 2)
    grid->MarkSection({ { i, 0 }, { 1, 8 } }, FBGridSectionMark::AlternateBackground);

  FBParamsDependencies dependencies = {};
  FBTopoIndices indices = { (int)FFModuleType::Osci, moduleSlot };
  dependencies.visible.audio.WhenSimple({ (int)FFOsciParam::Type }, [](auto const& vs) { return vs[0] == (int)FFOsciType::String; });
  return plugGUI->StoreComponent<FBParamsDependentComponent>(plugGUI, grid, 0, indices, dependencies);
}

static Component*
MakeOsciSectionAudioIn(FBPlugGUI* plugGUI, int moduleSlot)
{
  auto topo = plugGUI->HostContext()->Topo();
  std::vector<int> columnSizes = { 0, 1, 0, 0, 0, 0 };
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 0, 0, 0, 0 }, columnSizes);
  grid->SetFixedRowHeight(FBDetailRowHeight);

  auto source = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInSource, 0 } });
  grid->Add(0, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, source));
  grid->Add(0, 1, plugGUI->StoreComponent<FBParamComboBox>(plugGUI, source));
  auto inputGain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInGain, 0 } });
  grid->Add(1, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, inputGain));
  grid->Add(1, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, inputGain, Slider::SliderStyle::LinearHorizontal));
  auto inputBal = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInBal, 0 } });
  grid->Add(2, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, inputBal));
  grid->Add(2, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, inputBal, Slider::SliderStyle::LinearHorizontal));
  auto lpFreq = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInLPFreq, 0 } });
  grid->Add(3, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpFreq));
  grid->Add(3, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpFreq, Slider::SliderStyle::LinearHorizontal));
  auto lpRes = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInLPRes, 0 } });
  grid->Add(3, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpRes));
  grid->Add(3, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpRes, Slider::SliderStyle::RotaryVerticalDrag));
  auto lpOn = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInLPOn, 0 } });
  grid->Add(3, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpOn));
  grid->Add(3, 5, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, lpOn));
  auto hpFreq = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInHPFreq, 0 } });
  grid->Add(4, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpFreq));
  grid->Add(4, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpFreq, Slider::SliderStyle::LinearHorizontal));
  auto hpRes = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInHPRes, 0 } });
  grid->Add(4, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpRes));
  grid->Add(4, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpRes, Slider::SliderStyle::RotaryVerticalDrag));
  auto hpOn = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::AudioInHPOn, 0 } });
  grid->Add(4, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpOn));
  grid->Add(4, 5, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, hpOn));

  for (int i = 0; i < 5; i += 2)
    grid->MarkSection({ { i, 0 }, { 1, 6 } }, FBGridSectionMark::AlternateBackground);

  FBParamsDependencies dependencies = {};
  FBTopoIndices indices = { (int)FFModuleType::Osci, moduleSlot };
  dependencies.visible.audio.WhenSimple({ (int)FFOsciParam::Type }, [](auto const& vs) { return vs[0] == (int)FFOsciType::AudioIn; });
  return plugGUI->StoreComponent<FBParamsDependentComponent>(plugGUI, grid, 0, indices, dependencies);
}

static void
RevertPreviewedOsciSample(FFPlugGUI* plugGUI, int moduleSlot)
{
  if (plugGUI->osciSampleIsPreviewed && plugGUI->hadOsciSampleBeforePreview)
    plugGUI->HostContext()->SetGUIAndDSPAudioClip(
      FFOsciSampleSlotIds[moduleSlot], 
      plugGUI->osciSampleGuiBeforePreview, 
      plugGUI->osciSampleDspBeforePreview);
  if (plugGUI->osciSampleIsPreviewed && !plugGUI->hadOsciSampleBeforePreview)
    plugGUI->HostContext()->RemoveGUIAndDSPAudioClip(FFOsciSampleSlotIds[moduleSlot]);
  plugGUI->osciSampleIsPreviewed = false;
  plugGUI->osciSampleGuiBeforePreview = {};
  plugGUI->osciSampleDspBeforePreview = {};
  plugGUI->hadOsciSampleBeforePreview = false;
}

static bool
LoadOsciSampleCore(FFPlugGUI* plugGUI, int moduleSlot, juce::File const& file)
{
  if (!file.exists())
    return false;

  FBAudioClip dspClip;
  if (!FBAudioFileRead(file.getFullPathName().toStdString(), dspClip))
  {
    AlertWindow::showAsync(MessageBoxOptions()
      .withIconType(MessageBoxIconType::WarningIcon)
      .withTitle("Error")
      .withMessage("Unrecognized audio file.")
      .withButton("OK")
      .withParentComponent(plugGUI), [](int) {});
    return false;
  }

  FBAudioClip guiClip;
  guiClip.name = dspClip.name;
  guiClip.channels = dspClip.channels;
  guiClip.sampleRate = dspClip.sampleRate;
  guiClip.originalSampleRate = dspClip.originalSampleRate;

  if (dspClip.data.size() <= FFOsciSamplerGUISampleCount)
    guiClip.data = dspClip.data;
  else
  {
    juce::LagrangeInterpolator resampler;
    guiClip.data.resize(FFOsciSamplerGUISampleCount);
    double speedRatio = dspClip.data.size() / (double)FFOsciSamplerGUISampleCount;
    guiClip.sampleRate = (int)(dspClip.sampleRate / speedRatio);
    resampler.process(speedRatio, dspClip.data.data(), guiClip.data.data(), FFOsciSamplerGUISampleCount);
  }

  plugGUI->HostContext()->SetGUIAndDSPAudioClip(FFOsciSampleSlotIds[moduleSlot], guiClip, dspClip);
  return true;
}

static void 
LoadOsciSample(FFPlugGUI* plugGUI, int moduleSlot, juce::File const& file, bool loadAsPreview)
{ 
  if (!loadAsPreview)
  {
    if(!LoadOsciSampleCore(plugGUI, moduleSlot, file))
      return;
    plugGUI->osciSampleIsPreviewed = false;
    plugGUI->osciSampleGuiBeforePreview = {};
    plugGUI->osciSampleDspBeforePreview = {};
    plugGUI->hadOsciSampleBeforePreview = false;
    return;
  }

  if (!plugGUI->osciSampleIsPreviewed)
  {
    plugGUI->osciSampleIsPreviewed = true;
    plugGUI->osciSampleGuiBeforePreview = {};
    plugGUI->osciSampleDspBeforePreview = {};
    plugGUI->hadOsciSampleBeforePreview = false;

    FBAudioClip currentDspClip;
    FBAudioClip const* currentGuiClip = plugGUI->HostContext()->FindGUIAudioClip(FFOsciSampleSlotIds[moduleSlot]);
    if (currentGuiClip != nullptr && plugGUI->HostContext()->PullDSPAudioClipToGUI(FFOsciSampleSlotIds[moduleSlot], currentDspClip))
    {
      plugGUI->osciSampleGuiBeforePreview = FBAudioClip(*currentGuiClip);
      plugGUI->osciSampleDspBeforePreview = FBAudioClip(currentDspClip);
      plugGUI->hadOsciSampleBeforePreview = true;
    }
  }

  LoadOsciSampleCore(plugGUI, moduleSlot, file);
}

static Component*
MakeOsciSectionSample(FFPlugGUI* plugGUI, int moduleSlot)
{
  auto upperGrid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 0, 0 }, std::vector<int> { 1, 1 });
  upperGrid->SetFixedRowHeight(FBDetailRowHeight);
  auto load = plugGUI->StoreComponent<FBAutoSizeButton>(plugGUI, "Load");
  load->setTooltip("Load Sample");
  load->onClick = [plugGUI, moduleSlot]() {
    plugGUI->LoadAnyFile(true, "Load Sample", "wav", "Wav Files", 
      [plugGUI, moduleSlot](juce::File const& file) {
        LoadOsciSample(plugGUI, moduleSlot, file, false);
      },
      [plugGUI, moduleSlot](juce::File const& file) {
        LoadOsciSample(plugGUI, moduleSlot, file, true);
      },
      [plugGUI, moduleSlot]() {
        RevertPreviewedOsciSample(plugGUI, moduleSlot);
      }
    );
  };
  upperGrid->Add(0, 0, load);

  auto clear = plugGUI->StoreComponent<FBAutoSizeButton>(plugGUI, "Clear");
  clear->setTooltip("Clear Sample");
  clear->onClick = [plugGUI, moduleSlot]() {
    plugGUI->HostContext()->RemoveGUIAndDSPAudioClip(FFOsciSampleSlotIds[moduleSlot]);
  };
  upperGrid->Add(0, 1, clear);

  auto nameGrid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0 }, std::vector<int> { 0, 1 });
  nameGrid->SetFixedRowHeight(FBDetailRowHeight);
  auto nameLabel = plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Name");
  nameGrid->Add(0, 0, nameLabel);
  auto name = plugGUI->StoreComponent<FBAutoSizeLabel2>(true, false, false, 150);
  nameGrid->Add(0, 1, name);
  upperGrid->Add(1, 0, 1, 2, nameGrid);

  auto rateGrid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0 }, std::vector<int> { 0, 1 });
  rateGrid->SetFixedRowHeight(FBDetailRowHeight);
  auto rateLabel = plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, "Sample Rate");
  rateGrid->Add(0, 0, rateLabel);
  auto rate = plugGUI->StoreComponent<FBAutoSizeLabel2>(true, false, false, 150);
  rateGrid->Add(0, 1, rate);
  upperGrid->Add(2, 0, 1, 2, rateGrid);

  auto clip = plugGUI->HostContext()->FindGUIAudioClip(FFOsciSampleSlotIds[moduleSlot]);
  if (clip != nullptr)
  {
    name->setText(clip->name, dontSendNotification);
    rate->setText(std::to_string(clip->originalSampleRate), dontSendNotification);
  }
  else
  {
    name->setText("No Sample Loaded", dontSendNotification);
    rate->setText("", dontSendNotification);
  }

  plugGUI->onGUIAudioClipsChanged[FFOsciSampleSlotIds[moduleSlot]] = [plugGUI, name, rate, moduleSlot]() {
    std::string newName = "No Sample Loaded";
    std::string newRate = "";
    auto clip = plugGUI->HostContext()->FindGUIAudioClip(FFOsciSampleSlotIds[moduleSlot]);
    if (clip != nullptr)
    {
      newName = clip->name;
      newRate = std::to_string(clip->originalSampleRate);
    }
    name->setText(newName, dontSendNotification);
    rate->setText(newRate, dontSendNotification);
  };

  auto topo = plugGUI->HostContext()->Topo();
  std::vector<int> columnSizes = { 0, 1, 0, 0, 0, 0 };
  auto lowerGrid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 0, 0 }, columnSizes);
  lowerGrid->SetFixedRowHeight(FBDetailRowHeight);

  auto inputGain = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleGain, 0 } });
  lowerGrid->Add(0, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, inputGain));
  lowerGrid->Add(0, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, inputGain, Slider::SliderStyle::LinearHorizontal));
  auto lpFreq = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleLPFreq, 0 } });
  lowerGrid->Add(1, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpFreq));
  lowerGrid->Add(1, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpFreq, Slider::SliderStyle::LinearHorizontal));
  auto lpRes = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleLPRes, 0 } });
  lowerGrid->Add(1, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpRes));
  lowerGrid->Add(1, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, lpRes, Slider::SliderStyle::RotaryVerticalDrag));
  auto lpOn = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleLPOn, 0 } });
  lowerGrid->Add(1, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, lpOn));
  lowerGrid->Add(1, 5, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, lpOn));
  auto hpFreq = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleHPFreq, 0 } });
  lowerGrid->Add(2, 0, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpFreq));
  lowerGrid->Add(2, 1, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpFreq, Slider::SliderStyle::LinearHorizontal));
  auto hpRes = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleHPRes, 0 } });
  lowerGrid->Add(2, 2, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpRes));
  lowerGrid->Add(2, 3, plugGUI->StoreComponent<FBParamSlider>(plugGUI, hpRes, Slider::SliderStyle::RotaryVerticalDrag));
  auto hpOn = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::SampleHPOn, 0 } });
  lowerGrid->Add(2, 4, plugGUI->StoreComponent<FBParamLabel>(plugGUI, hpOn));
  lowerGrid->Add(2, 5, plugGUI->StoreComponent<FBParamToggleButton>(plugGUI, hpOn));

  for (int i = 0; i < 3; i += 2)
    lowerGrid->MarkSection({ { i, 0 }, { 1, 6 } }, FBGridSectionMark::AlternateBackground);

  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 0 }, std::vector<int> { 1 });
  grid->Add(0, 0, upperGrid);
  grid->Add(1, 0, lowerGrid);

  FBParamsDependencies dependencies = {};  
  FBTopoIndices indices = { (int)FFModuleType::Osci, moduleSlot };
  dependencies.visible.audio.WhenSimple({ (int)FFOsciParam::Type }, [](auto const& vs) { return vs[0] == (int)FFOsciType::Sample; });
  return plugGUI->StoreComponent<FBParamsDependentComponent>(plugGUI, grid, 0, indices, dependencies);
}

static Component*
MakeOsciTab(FBPlugGUI* plugGUI, int moduleSlot)
{
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 1 }, std::vector<int> { 1, 0 });
  grid->Add(0, 0, MakeOsciSectionMain(plugGUI, moduleSlot));
  grid->Add(0, 1, MakeOsciSectionUni(plugGUI, moduleSlot));
  return plugGUI->StoreComponent<FBModuleComponent>(plugGUI, (int)FFModuleType::Osci, moduleSlot, grid);
}

static Component*
MakeOsciDetail(FFPlugGUI* plugGUI, int moduleSlot)
{
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 1 }, std::vector<int> { 1 });
  grid->Add(0, 0, MakeOsciSectionWave(plugGUI, moduleSlot));
  grid->Add(0, 0, MakeOsciSectionFM(plugGUI, moduleSlot));
  grid->Add(0, 0, MakeOsciSectionString(plugGUI, moduleSlot));
  grid->Add(0, 0, MakeOsciSectionAudioIn(plugGUI, moduleSlot));
  grid->Add(0, 0, MakeOsciSectionSample(plugGUI, moduleSlot));
  return plugGUI->StoreComponent<FBMarginComponent>(plugGUI, false, false, true, false, grid);
}

Component*
FFMakeOsciGUI(FFPlugGUI* plugGUI)
{
  FB_LOG_ENTRY_EXIT();
  auto select = plugGUI->StoreComponent<FBSelectComponent>(plugGUI, "OSC", 1, 12, std::vector<int> { 1, 1 }, std::vector<int> { 1, 1 }, [plugGUI]() {
    for (int i = 0; i < FFOsciCount; i++)
      if (plugGUI->HostContext()->GetAudioParamList<FFOsciType>({ { (int)FFModuleType::Osci, i }, { (int)FFOsciParam::Type, 0 } }) != FFOsciType::Off)
        return i + 1;
    return 1; 
  });
  for (int i = 0; i < FFOsciCount; i++)
  {
    int r = i / 2;
    int c = i % 2;
    select->AddSelector(r, c, { (int)FFModuleType::Osci, i }, std::to_string(i + 1), true, "", MakeOsciTab(plugGUI, i));
  }
  return plugGUI->StoreComponent<FBThemedComponent>(plugGUI, (int)FFThemedComponentId::OscSelector, select);
}

Component*
FFMakeOsciDetailGUI(FFPlugGUI* plugGUI, int moduleSlot)
{
  FB_LOG_ENTRY_EXIT();
  auto topo = plugGUI->HostContext()->Topo();
  int index = topo->moduleTopoToRuntime.at({ (int)FFModuleType::Osci, moduleSlot });
  auto name = topo->modules[index].name;
  auto type = topo->audio.ParamAtTopo({ { (int)FFModuleType::Osci, moduleSlot }, { (int)FFOsciParam::Type, 0 } });
  auto grid = plugGUI->StoreComponent<FBGridComponent>(plugGUI, true, std::vector<int> { 0, 1 }, std::vector<int> { 1, 1 });
  grid->Add(0, 0, plugGUI->StoreComponent<FBAutoSizeLabel>(plugGUI, FBAsciiToUpper(name), FBLabelAlign::Right, FBLabelColors::PrimaryForeground));
  grid->Add(0, 1, plugGUI->StoreComponent<FBParamDisplayLabel>(plugGUI, type));
  grid->Add(1, 0, 1, 2, MakeOsciDetail(plugGUI, moduleSlot));
  grid->MarkSection({ { 0, 0 }, { 1, 2 } }, FBGridSectionMark::DefaultBackground);
  auto card = plugGUI->StoreComponent<FBCardComponent>(plugGUI, grid);
  auto margin = plugGUI->StoreComponent<FBMarginComponent>(plugGUI, true, true, false, true, card);
  return plugGUI->StoreComponent<FBModuleComponent>(plugGUI, (int)FFModuleType::Osci, moduleSlot, margin);
}