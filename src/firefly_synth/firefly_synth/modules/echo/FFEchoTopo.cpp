#include <firefly_synth/shared/FFPlugTopo.hpp>
#include <firefly_synth/shared/FFTopoDetail.hpp>
#include <firefly_synth/modules/echo/FFEchoTopo.hpp>
#include <firefly_synth/modules/echo/FFEchoGraph.hpp>
#include <firefly_base/base/topo/static/FBStaticModule.hpp>

static std::vector<FBBarsItem>
MakeEchoBarsItems()
{
  return FBMakeBarsItems(true, { 1, 128 }, { 4, 1 });
}

static std::vector<FBBarsItem>
MakeEchoSmoothBarsItems()
{
  return FBMakeBarsItems(false, { 1, 16 }, { 4, 1 });
}

std::string 
FFEchoOrderToString(FFEchoOrder order)
{
  switch (order)
  {
  case FFEchoOrder::TapsToFeedbackToReverb: return "T\U00002192F\U00002192R";
  case FFEchoOrder::TapsToReverbToFeedback: return "T\U00002192R\U00002192F";
  case FFEchoOrder::FeedbackToTapsToReverb: return "F\U00002192T\U00002192R";
  case FFEchoOrder::FeedbackToReverbToTaps: return "F\U00002192R\U00002192T";
  case FFEchoOrder::ReverbToTapsToFeedback: return "R\U00002192T\U00002192F";
  case FFEchoOrder::ReverbToFeedbackToTaps: return "R\U00002192F\U00002192T";
  default: FB_ASSERT(false); return "";
  }
}

std::string 
FFGEchoTargetToString(FFGEchoTarget target)
{
  switch (target)
  {
  case FFGEchoTarget::Off: return "Off";
  case FFGEchoTarget::MixIn: return "GMix In";
  case FFGEchoTarget::MixOut: return "GMix Out";
  case FFGEchoTarget::VoiceMix: return "VMix";
  case FFGEchoTarget::AudioIn: return "Audio In";
  case FFGEchoTarget::Sidechain: return "Sidechain";
  case FFGEchoTarget::FX1In: return "GFX1 In";
  case FFGEchoTarget::FX1Out: return "GFX1 Out";
  case FFGEchoTarget::FX2In: return "GFX2 In";
  case FFGEchoTarget::FX2Out: return "GFX2 Out";
  case FFGEchoTarget::FX3In: return "GFX3 In";
  case FFGEchoTarget::FX3Out: return "GFX3 Out";
  case FFGEchoTarget::FX4In: return "GFX4 In";
  case FFGEchoTarget::FX4Out: return "GFX4 Out";
  default: FB_ASSERT(false); return "";
  }
}

std::string 
FFVEchoTargetToString(FFVEchoTarget target)
{
  switch (target)
  {
  case FFVEchoTarget::Off: return "Off";
  case FFVEchoTarget::MixIn: return "VMIx In";
  case FFVEchoTarget::MixOut: return "VMix Out";
  case FFVEchoTarget::OscMix: return "Osc Mix";
  case FFVEchoTarget::Osc1PreMix: return "Osc 1 PreMix";
  case FFVEchoTarget::Osc1PostMix: return "Osc 1 PostMix";
  case FFVEchoTarget::Osc2PreMix: return "Osc 2 PreMix";
  case FFVEchoTarget::Osc2PostMix: return "Osc 2 PostMix";
  case FFVEchoTarget::Osc3PreMix: return "Osc 3 PreMix";
  case FFVEchoTarget::Osc3PostMix: return "Osc 3 PostMix";
  case FFVEchoTarget::Osc4PreMix: return "Osc 4 PreMix";
  case FFVEchoTarget::Osc4PostMix: return "Osc 4 PostMix";
  case FFVEchoTarget::FX1In: return "VFX1 In";
  case FFVEchoTarget::FX1Out: return "VFX1 Out";
  case FFVEchoTarget::FX2In: return "VFX2 In";
  case FFVEchoTarget::FX2Out: return "VFX2 Out";
  case FFVEchoTarget::FX3In: return "VFX3 In";
  case FFVEchoTarget::FX3Out: return "VFX3 Out";
  case FFVEchoTarget::FX4In: return "VFX4 In";
  case FFVEchoTarget::FX4Out: return "VFX4 Out";
  default: FB_ASSERT(false); return "";
  }
}

std::unique_ptr<FBStaticModule>
FFMakeEchoTopo(bool global, bool isFx)
{
  std::string prefix = global ? "G" : "V";
  auto result = std::make_unique<FBStaticModule>();
  result->voice = !global;
  result->name = global? "GEcho": "VEcho";
  result->slotCount = 1;
  result->detailGraphUpperLowerText = true;
  result->detailGraphCount = (int)FFEchoModule::Count;
  result->detailGraphLayout = FBModuleGraphLayout::TopToBottom;
  result->graphRenderer = global ? FFEchoRenderGraph<true>: FFEchoRenderGraph<false>;
  result->id = prefix + "{B979D7BD-65A2-42E4-A7B2-3A48BBFFDE23}";
  result->params.resize((int)FFEchoParam::Count);
  result->voiceModuleExchangeAddr = FFSelectVoiceModuleExchangeAddr([](auto& state) { return &state.vEcho; });
  result->globalModuleExchangeAddr = FFSelectGlobalModuleExchangeAddr([](auto& state) { return &state.gEcho; });
  auto selectVoiceModule = [](auto& state) { return &state.voice.vEcho; };
  auto selectGlobalModule = [](auto& state) { return &state.global.gEcho; };
      
  auto& vTargetOrGTarget = result->params[(int)FFEchoParam::VTargetOrGTarget];
  vTargetOrGTarget.mode = FBParamMode::Block;
  vTargetOrGTarget.slotCount = 1;
  vTargetOrGTarget.id = prefix + "{60F7D173-C5F9-46AD-A108-D17D40FE4C1D}";
  vTargetOrGTarget.description = "Echo Target Stage";
  vTargetOrGTarget.name = "Target";
  vTargetOrGTarget.defaultText = global && isFx? FFGEchoTargetToString(FFGEchoTarget::AudioIn): "Off";
  vTargetOrGTarget.type = FBParamType::List;
  auto selectVTargetOrGTarget = [](auto& module) { return &module.block.vTargetOrGTarget; };
  vTargetOrGTarget.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectVTargetOrGTarget);
  vTargetOrGTarget.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectVTargetOrGTarget);
  vTargetOrGTarget.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectVTargetOrGTarget);
  vTargetOrGTarget.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectVTargetOrGTarget);
  vTargetOrGTarget.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectVTargetOrGTarget);
  if (global)
    vTargetOrGTarget.List().items = {
      { "{90701058-1399-4D0A-B098-AE5AFFB9123C}", FFGEchoTargetToString(FFGEchoTarget::Off) },
      { "{38A69D55-AB3E-49F2-9CCD-44917FD24597}", FFGEchoTargetToString(FFGEchoTarget::MixIn)  },
      { "{C510F9C1-13A6-4929-A7EA-7C5F79BA6E42}", FFGEchoTargetToString(FFGEchoTarget::MixOut)  },
      { "{9A195809-A9A8-454A-ACD1-5376892EE416}", FFGEchoTargetToString(FFGEchoTarget::VoiceMix)  },
      { "{746FE368-54F7-4BCA-A883-9B3C40163C84}", FFGEchoTargetToString(FFGEchoTarget::AudioIn)  },
      { "{02F1846A-E2BC-4A84-AD91-C64B5F51B2DB}", FFGEchoTargetToString(FFGEchoTarget::Sidechain)  },
      { "{CDE64B50-C65D-43E9-B52E-325F544E5175}", FFGEchoTargetToString(FFGEchoTarget::FX1In)  },
      { "{1C7AA2CC-2116-45E4-B7C2-AA9678CC15B5}", FFGEchoTargetToString(FFGEchoTarget::FX1Out)  },
      { "{68C1469F-96FF-47D7-8A2E-B24309E10031}", FFGEchoTargetToString(FFGEchoTarget::FX2In)  },
      { "{A043114B-C471-46A8-A526-B93E1897B1A0}", FFGEchoTargetToString(FFGEchoTarget::FX2Out)  },
      { "{883FA130-AB68-42D5-B56A-C61039DAD9A6}", FFGEchoTargetToString(FFGEchoTarget::FX3In)  },
      { "{56CE90EE-F9D0-4CCF-93B8-9BB0501DCBEF}", FFGEchoTargetToString(FFGEchoTarget::FX3Out)  },
      { "{80ECC9AA-AC6B-44DC-B305-43057720A4AC}", FFGEchoTargetToString(FFGEchoTarget::FX4In)  },
      { "{050E8D54-BFD2-4821-B14F-717D161D69DB}", FFGEchoTargetToString(FFGEchoTarget::FX4Out)  } };
  else
    vTargetOrGTarget.List().items = {
      { "{0EFCD973-BAA5-47B9-B61B-23FC8B82DC03}", FFVEchoTargetToString(FFVEchoTarget::Off) },
      { "{41E82846-7503-4DBA-B2B2-880482DE7970}", FFVEchoTargetToString(FFVEchoTarget::MixIn) },
      { "{4E37CD52-00B3-455A-9958-99F7ACBE544E}", FFVEchoTargetToString(FFVEchoTarget::MixOut) },
      { "{CFD09E84-2938-4113-867F-31941D722578}", FFVEchoTargetToString(FFVEchoTarget::OscMix) },
      { "{26FABB4C-7E94-4CAF-ABC3-7ED3610D514E}", FFVEchoTargetToString(FFVEchoTarget::Osc1PreMix) },
      { "{12F8A4E6-7D4F-4E7E-80AC-3502B801C76E}", FFVEchoTargetToString(FFVEchoTarget::Osc1PostMix) },
      { "{66805E87-E1B2-4B1C-87F1-487CAF824EE7}", FFVEchoTargetToString(FFVEchoTarget::Osc2PreMix) },
      { "{75EB8B97-D30E-4912-BDDD-656E267FD698}", FFVEchoTargetToString(FFVEchoTarget::Osc2PostMix) },
      { "{6FB91E2B-179B-43BA-BBD8-7C1DDF2EDD15}", FFVEchoTargetToString(FFVEchoTarget::Osc3PreMix)},
      { "{E3C5A47A-68D7-4FF5-BEE4-9C022736263C}", FFVEchoTargetToString(FFVEchoTarget::Osc3PostMix) },
      { "{3004C2C5-BBE2-47F1-93AE-C4E5CE4618C7}", FFVEchoTargetToString(FFVEchoTarget::Osc4PreMix) },
      { "{C42EFDE3-444D-42EA-906D-FE5563E86250}", FFVEchoTargetToString(FFVEchoTarget::Osc4PostMix) },
      { "{76D95D3E-0D97-434A-B960-A7BD3667F57D}", FFVEchoTargetToString(FFVEchoTarget::FX1In) },
      { "{F7432F58-5DA1-45DD-9B02-90D32ABE6B3F}", FFVEchoTargetToString(FFVEchoTarget::FX1Out) },
      { "{371838D8-5D97-459E-A553-29CB416793DE}", FFVEchoTargetToString(FFVEchoTarget::FX2In) },
      { "{4379BE69-288E-4C96-81C0-10BF312E73C9}", FFVEchoTargetToString(FFVEchoTarget::FX2Out) },
      { "{CBA10ED2-7C2F-4312-BBD9-45957AD840D7}", FFVEchoTargetToString(FFVEchoTarget::FX3In) },
      { "{F2E5F511-BC7C-4759-9FCC-98E369E6B641}", FFVEchoTargetToString(FFVEchoTarget::FX3Out) },
      { "{D9140819-6982-4B2C-883E-0D6325815FB8}", FFVEchoTargetToString(FFVEchoTarget::FX4In) },
      { "{86AA4803-EA25-4C52-B2AB-0CEEA44BE0C0}", FFVEchoTargetToString(FFVEchoTarget::FX4Out) } };

  auto& order = result->params[(int)FFEchoParam::Order];
  order.mode = FBParamMode::Block;
  order.slotCount = 1;
  order.name = "Order";
  order.defaultText = "T\U00002192F\U00002192R";
  order.id = prefix + "{D84A623A-7F5C-40C6-A892-A441497783CD}";
  order.description = "Echo Processing Order";
  order.type = FBParamType::List;
  order.List().items = {
    { "{90701058-1399-4D0A-B098-AE5AFFB9123C}", FFEchoOrderToString(FFEchoOrder::TapsToFeedbackToReverb) },
    { "{9A195809-A9A8-454A-ACD1-5376892EE416}", FFEchoOrderToString(FFEchoOrder::TapsToReverbToFeedback) },
    { "{883FA130-AB68-42D5-B56A-C61039DAD9A6}", FFEchoOrderToString(FFEchoOrder::FeedbackToTapsToReverb) },
    { "{56CE90EE-F9D0-4CCF-93B8-9BB0501DCBEF}", FFEchoOrderToString(FFEchoOrder::FeedbackToReverbToTaps) },
    { "{80ECC9AA-AC6B-44DC-B305-43057720A4AC}", FFEchoOrderToString(FFEchoOrder::ReverbToTapsToFeedback) },
    { "{050E8D54-BFD2-4821-B14F-717D161D69DB}", FFEchoOrderToString(FFEchoOrder::ReverbToFeedbackToTaps) } };
  auto selectOrder = [](auto& module) { return &module.block.order; };
  order.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectOrder);
  order.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectOrder);
  order.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectOrder);
  order.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectOrder);
  order.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectOrder);
  order.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget }, [](auto const& vs) { return vs[0] != 0; });

  auto& gain = result->params[(int)FFEchoParam::Gain];
  gain.mode = FBParamMode::Accurate;
  gain.defaultText = "200";
  gain.name = "Gain";
  gain.slotCount = 1;
  gain.unit = "%";
  gain.id = prefix + "{557D9FBC-0EA3-4DDD-914F-7C9E647E25E0}";
  gain.description = "Echo Input Gain";
  gain.type = FBParamType::Linear;
  gain.Linear().min = 0.0f;
  gain.Linear().max = 4.0f;
  gain.Linear().displayMultiplier = 100.0f;
  auto selectGain = [](auto& module) { return &module.acc.gain; };
  gain.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectGain);
  gain.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectGain);
  gain.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectGain);
  gain.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectGain);
  gain.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectGain);
  gain.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget }, [](auto const& vs) { return vs[0] != 0; });

  auto& sync = result->params[(int)FFEchoParam::Sync];
  sync.mode = FBParamMode::Block;
  sync.name = "Tempo Sync";
  sync.display = "Sync";
  sync.slotCount = 1;
  sync.id = prefix + "{6CBE8845-0C59-4A95-B9F7-24C7AA061DFA}";
  sync.description = "Echo Tempo Sync";
  sync.defaultText = "Off";
  sync.type = FBParamType::Boolean;
  auto selectSync = [](auto& module) { return &module.block.sync; };
  sync.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectSync);
  sync.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectSync);
  sync.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectSync);
  sync.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectSync);
  sync.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectSync);
  sync.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget }, [](auto const& vs) { return vs[0] != 0; });

  auto& delaySmoothTime = result->params[(int)FFEchoParam::DelaySmoothTime];
  delaySmoothTime.mode = FBParamMode::Block;
  delaySmoothTime.defaultText = "500";
  delaySmoothTime.display = "Smooth";
  delaySmoothTime.name = "Delay Smooth Length Time";
  delaySmoothTime.slotCount = 1;
  delaySmoothTime.unit = "Ms";
  delaySmoothTime.id = prefix + "{8694FBC8-003F-47B3-BB0E-8FB610CD4BD1}";
  delaySmoothTime.description = "Echo Delay Smoothing Time";
  delaySmoothTime.type = FBParamType::Linear;
  delaySmoothTime.Linear().min = 0.02f;
  delaySmoothTime.Linear().max = 5.0f;
  delaySmoothTime.Linear().editSkewFactor = 0.5f;
  delaySmoothTime.Linear().displayMultiplier = 1000;
  auto selectDelaySmoothTime = [](auto& module) { return &module.block.delaySmoothTime; };
  delaySmoothTime.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectDelaySmoothTime);
  delaySmoothTime.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectDelaySmoothTime);
  delaySmoothTime.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectDelaySmoothTime);
  delaySmoothTime.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectDelaySmoothTime);
  delaySmoothTime.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectDelaySmoothTime);
  delaySmoothTime.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] == 0; });
  delaySmoothTime.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0 && vs[1] == 0; });

  auto& delaySmoothBars = result->params[(int)FFEchoParam::DelaySmoothBars];
  delaySmoothBars.mode = FBParamMode::Block;
  delaySmoothBars.display = "Smooth";
  delaySmoothBars.name = "Delay Smooth Length Bars";
  delaySmoothBars.slotCount = 1;
  delaySmoothBars.unit = "Bars";
  delaySmoothBars.id = prefix + "{5554CC4B-29E6-4F3C-8FFE-95947033676C}";
  delaySmoothBars.description = "Echo Delay Smoothing Bars";
  delaySmoothBars.defaultText = "1/4";
  delaySmoothBars.type = FBParamType::Bars;
  delaySmoothBars.Bars().items = MakeEchoSmoothBarsItems();
  auto selectDelaySmoothBars = [](auto& module) { return &module.block.delaySmoothBars; };
  delaySmoothBars.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectDelaySmoothBars);
  delaySmoothBars.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectDelaySmoothBars);
  delaySmoothBars.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectDelaySmoothBars);
  delaySmoothBars.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectDelaySmoothBars);
  delaySmoothBars.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectDelaySmoothBars);
  delaySmoothBars.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0; });
  delaySmoothBars.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  // only used for voice, but we still share the gui
  auto& voiceExtendTime = result->params[(int)FFEchoParam::VoiceExtendTime];
  voiceExtendTime.mode = FBParamMode::VoiceStart;
  voiceExtendTime.defaultText = "1000";
  voiceExtendTime.display = "Voice Extend";
  voiceExtendTime.name = "Voice Extend Time";
  voiceExtendTime.slotCount = 1;
  voiceExtendTime.unit = "Ms";
  voiceExtendTime.id = prefix + "{1FD9788A-41D1-4705-AF68-29956B1337E1}";
  voiceExtendTime.description = "Echo Voice Lifetime Extend Full Scale Time";
  voiceExtendTime.type = FBParamType::Linear;
  voiceExtendTime.Linear().min = 0.0f;
  voiceExtendTime.Linear().max = 5.0f;
  voiceExtendTime.Linear().editSkewFactor = 0.5f;
  voiceExtendTime.Linear().displayMultiplier = 1000;
  auto selectVoiceExtendTime = [](auto& module) { return &module.voiceStart.voiceExtendTime; };
  voiceExtendTime.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectVoiceExtendTime);
  voiceExtendTime.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectVoiceExtendTime);
  voiceExtendTime.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectVoiceExtendTime);
  voiceExtendTime.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectVoiceExtendTime);
  voiceExtendTime.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectVoiceExtendTime);
  voiceExtendTime.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] == 0; });
  voiceExtendTime.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] != 0 && vs[1] == 0; });

  auto& voiceExtendBars = result->params[(int)FFEchoParam::VoiceExtendBars];
  voiceExtendBars.mode = FBParamMode::Block;
  voiceExtendBars.display = "Voice Extend";
  voiceExtendBars.name = "Voice Extend Bars";
  voiceExtendBars.slotCount = 1;
  voiceExtendBars.unit = "Bars";
  voiceExtendBars.id = prefix + "{4BFA9D36-87B5-403F-A05F-CB9D1A9D874E}";
  voiceExtendBars.description = "Echo Voice Lifetime Extend Full Scale Bars";
  voiceExtendBars.defaultText = "1/2";
  voiceExtendBars.type = FBParamType::Bars;
  voiceExtendBars.Bars().items = MakeEchoBarsItems();
  auto selectVoiceExtendBars = [](auto& module) { return &module.block.voiceExtendBars; };
  voiceExtendBars.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectVoiceExtendBars);
  voiceExtendBars.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectVoiceExtendBars);
  voiceExtendBars.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectVoiceExtendBars);
  voiceExtendBars.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectVoiceExtendBars);
  voiceExtendBars.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectVoiceExtendBars);
  voiceExtendBars.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] != 0; });
  voiceExtendBars.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] != 0 && vs[1] != 0; });
  
  auto& voiceFadeTime = result->params[(int)FFEchoParam::VoiceFadeTime];
  voiceFadeTime.mode = FBParamMode::VoiceStart;
  voiceFadeTime.defaultText = "1000";
  voiceFadeTime.display = "Voice Fade";
  voiceFadeTime.name = "Voice Fade Time";
  voiceFadeTime.slotCount = 1;
  voiceFadeTime.unit = "Ms";
  voiceFadeTime.id = prefix + "{13DB349F-81B4-415D-B79D-F742632E0036}";
  voiceFadeTime.description = "Echo Voice Lifetime Extend Linear Fade Time";
  voiceFadeTime.type = FBParamType::Linear;
  voiceFadeTime.Linear().min = 0.0f;
  voiceFadeTime.Linear().max = 5.0f;
  voiceFadeTime.Linear().editSkewFactor = 0.5f;
  voiceFadeTime.Linear().displayMultiplier = 1000;
  auto selectVoiceFadeTime = [](auto& module) { return &module.voiceStart.voiceFadeTime; };
  voiceFadeTime.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectVoiceFadeTime);
  voiceFadeTime.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectVoiceFadeTime);
  voiceFadeTime.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectVoiceFadeTime);
  voiceFadeTime.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectVoiceFadeTime);
  voiceFadeTime.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectVoiceFadeTime);
  voiceFadeTime.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] == 0; });
  voiceFadeTime.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] != 0 && vs[1] == 0; });

  auto& voiceFadeBars = result->params[(int)FFEchoParam::VoiceFadeBars];
  voiceFadeBars.mode = FBParamMode::Block;
  voiceFadeBars.display = "Voice Fade";
  voiceFadeBars.name = "Voice Fade Bars";
  voiceFadeBars.slotCount = 1;
  voiceFadeBars.unit = "Bars";
  voiceFadeBars.id = prefix + "{FB75B598-21C8-4D33-B296-F471F1AFD95A}";
  voiceFadeBars.description = "Echo Voice Lifetime Extend Linear Fade Bars";
  voiceFadeBars.defaultText = "1/2";
  voiceFadeBars.type = FBParamType::Bars;
  voiceFadeBars.Bars().items = MakeEchoBarsItems();
  auto selectVoiceFadeBars = [](auto& module) { return &module.block.voiceFadeBars; };
  voiceFadeBars.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectVoiceFadeBars);
  voiceFadeBars.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectVoiceFadeBars);
  voiceFadeBars.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectVoiceFadeBars);
  voiceFadeBars.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectVoiceFadeBars);
  voiceFadeBars.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectVoiceFadeBars);
  voiceFadeBars.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] != 0; });
  voiceFadeBars.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::Sync }, [global](auto const& vs) { return !global && vs[0] != 0 && vs[1] != 0; });

  auto& tapsMix = result->params[(int)FFEchoParam::TapsMix];
  tapsMix.mode = FBParamMode::Accurate;
  tapsMix.unit = "%";
  tapsMix.defaultText = "33";
  tapsMix.name = "Taps Mix";
  tapsMix.display = "Mix";
  tapsMix.slotCount = 1;
  tapsMix.id = prefix + "{56DF16E6-A079-4E97-92D9-DA65826DB20F}";
  tapsMix.description = "Multi-Tap Delay Dry/Wet Mix";
  tapsMix.type = FBParamType::Identity;
  auto selectTapsMix = [](auto& module) { return &module.acc.tapsMix; };
  tapsMix.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapsMix);
  tapsMix.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapsMix);
  tapsMix.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapsMix);
  tapsMix.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapsMix);
  tapsMix.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapsMix);
  tapsMix.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& tapsOn = result->params[(int)FFEchoParam::TapsOn];
  tapsOn.mode = FBParamMode::Block;
  tapsOn.name = "Taps On";
  tapsOn.display = "Taps";
  tapsOn.slotCount = 1;
  tapsOn.defaultText = "Off";
  tapsOn.id = prefix + "{C5FAD167-9D4B-4640-AD46-0C3B55089197}";
  tapsOn.description = "Multi-Tap Delay Enabled";
  tapsOn.type = FBParamType::Boolean;
  auto selectTapsOn = [](auto& module) { return &module.block.tapsOn; };
  tapsOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapsOn);
  tapsOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapsOn);
  tapsOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapsOn);
  tapsOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapsOn);
  tapsOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapsOn);
  tapsOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget }, [](auto const& vs) { return vs[0] != 0; });

  auto& tapOn = result->params[(int)FFEchoParam::TapOn];
  tapOn.mode = FBParamMode::Block;
  tapOn.name = "Tap On";
  tapOn.display = "Tap";
  tapOn.slotCount = FFEchoTapCount;
  tapOn.defaultTextSelector = [](int, int, int ps) { return ps < 4 ? "On" : "Off"; };
  tapOn.id = prefix + "{0EA26FE5-F45F-431E-9421-0FDD9E508CB8}";
  tapOn.description = "Multi-Tap Delay Tap Enabled";
  tapOn.type = FBParamType::Boolean;
  tapOn.slotFormatDisplay = true;
  auto selectTapOn = [](auto& module) { return &module.block.tapOn; };
  tapOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapOn);
  tapOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapOn);
  tapOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapOn);
  tapOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapOn);
  tapOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapOn);
  tapOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& tapLevel = result->params[(int)FFEchoParam::TapLevel];
  tapLevel.mode = FBParamMode::Accurate;
  tapLevel.unit = "%";
  tapLevel.name = "Tap Lvl";
  tapLevel.display = "Lvl";
  tapLevel.slotCount = FFEchoTapCount;
  tapLevel.id = prefix + "{E3633411-F79D-4D2A-A748-82E03A35434E}";
  tapLevel.description = "Multi-Tap Delay Tap Level";
  tapLevel.defaultTextSelector = [](int, int, int ps) { return ps == 0? "100": ps == 1? "80": ps == 2? "60": ps == 3? "40": "0"; };
  tapLevel.type = FBParamType::Identity;
  auto selectTapLevel = [](auto& module) { return &module.acc.tapLevel; };
  tapLevel.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapLevel);
  tapLevel.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapLevel);
  tapLevel.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapLevel);
  tapLevel.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapLevel);
  tapLevel.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapLevel);
  tapLevel.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });
    
  auto& tapDelayTime = result->params[(int)FFEchoParam::TapDelayTime];
  tapDelayTime.mode = FBParamMode::Accurate;
  tapDelayTime.display = "Dly";
  tapDelayTime.name = "Tap Dly Time";
  tapDelayTime.slotCount = FFEchoTapCount;
  tapDelayTime.unit = "Sec";
  tapDelayTime.id = prefix + "{7ADA9075-213B-4809-B32E-39B2794B010F}";
  tapDelayTime.description = "Multi-Tap Delay Tap Length Time";
  tapDelayTime.defaultTextSelector = [](int, int, int ps) { return ps == 0 ? "0.5" : ps == 1 ? "1" : ps == 2 ? "1.5" : ps == 3 ? "2" : "0"; };
  tapDelayTime.type = FBParamType::Linear;
  tapDelayTime.Linear().min = 0.0f;
  tapDelayTime.Linear().max = 10.0f;
  tapDelayTime.Linear().editSkewFactor = 0.5f;
  auto selectTapDelayTime = [](auto& module) { return &module.acc.tapDelayTime; };
  tapDelayTime.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapDelayTime);
  tapDelayTime.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapDelayTime);
  tapDelayTime.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapDelayTime);
  tapDelayTime.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapDelayTime);
  tapDelayTime.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapDelayTime);
  tapDelayTime.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] == 0; });
  tapDelayTime.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn, (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0 && vs[3] == 0; });

  auto& tapDelayBars = result->params[(int)FFEchoParam::TapDelayBars];
  tapDelayBars.mode = FBParamMode::Block;
  tapDelayBars.display = "Dly";
  tapDelayBars.name = "Tap Dly Bars";
  tapDelayBars.slotCount = FFEchoTapCount;
  tapDelayBars.unit = "Bars";
  tapDelayBars.id = prefix + "{BEDF76D3-211D-4A1F-AF42-85E9C4E5374F}";
  tapDelayBars.description = "Multi-Tap Delay Tap Length Bars";
  tapDelayBars.defaultTextSelector = [](int, int, int ps) { return ps == 0 ? "1/4" : ps == 1 ? "1/2" : ps == 2 ? "3/4" : ps == 3 ? "1/1" : "Off"; };
  tapDelayBars.type = FBParamType::Bars;
  tapDelayBars.Bars().items = MakeEchoBarsItems();
  auto selectTapDelayBars = [](auto& module) { return &module.block.tapDelayBars; };
  tapDelayBars.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapDelayBars);
  tapDelayBars.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapDelayBars);
  tapDelayBars.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapDelayBars);
  tapDelayBars.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapDelayBars);
  tapDelayBars.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapDelayBars);
  tapDelayBars.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0; });
  tapDelayBars.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn, (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0 && vs[3] != 0; });
   
  auto& tapBal = result->params[(int)FFEchoParam::TapBalance];
  tapBal.mode = FBParamMode::Accurate;
  tapBal.name = "Tap Bal";
  tapBal.display = "Bal";
  tapBal.slotCount = FFEchoTapCount;
  tapBal.unit = "%";
  tapBal.id = prefix + "{2DCCEE86-4381-4E7F-98B6-FA94059F253B}";
  tapBal.description = "Multi-Tap Delay Tap Stereo Balance";
  tapBal.defaultTextSelector = [](int, int, int ps) { return ps == 0 ? "-33" : ps == 1 ? "33" : ps == 2 ? "-67" : ps == 3 ? "67" : "0"; };
  tapBal.type = FBParamType::Linear;
  tapBal.Linear().displayMultiplier = 100;
  tapBal.Linear().min = -1.0f;
  tapBal.Linear().max = 1.0f;
  auto selectTapBal = [](auto& module) { return &module.acc.tapBalance; };
  tapBal.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapBal);
  tapBal.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapBal);
  tapBal.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapBal);
  tapBal.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapBal);
  tapBal.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapBal);
  tapBal.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& tapXOver = result->params[(int)FFEchoParam::TapXOver];
  tapXOver.mode = FBParamMode::Accurate;
  tapXOver.unit = "%";
  tapXOver.defaultText = "0";
  tapXOver.name = "Tap LRX";
  tapXOver.display = "LRX";
  tapXOver.slotCount = FFEchoTapCount;
  tapXOver.id = prefix + "{C26420EA-2838-44E8-AA57-A4CA8E1A4759}";
  tapXOver.description = "Multi-Tap Delay Tap Stereo Crossover";
  tapXOver.type = FBParamType::Identity;
  auto selectTapXOver = [](auto& module) { return &module.acc.tapXOver; };
  tapXOver.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapXOver);
  tapXOver.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapXOver);
  tapXOver.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapXOver);
  tapXOver.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapXOver);
  tapXOver.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapXOver);
  tapXOver.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& tapLPOn = result->params[(int)FFEchoParam::TapLPOn];
  tapLPOn.mode = FBParamMode::Block;
  tapLPOn.name = "Tap LP On";
  tapLPOn.display = "LPF";
  tapLPOn.slotCount = FFEchoTapCount;
  tapLPOn.defaultText = "Off";
  tapLPOn.id = prefix + "{483FDB57-3842-49B8-8B66-4A642A926D16}";
  tapLPOn.description = "Multi-Tap Delay Tap LP On";
  tapLPOn.type = FBParamType::Boolean;
  auto selectTapLPOn = [](auto& module) { return &module.block.tapLPOn; };
  tapLPOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapLPOn);
  tapLPOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapLPOn);
  tapLPOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapLPOn);
  tapLPOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapLPOn);
  tapLPOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapLPOn);
  tapLPOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& tapLPFreq = result->params[(int)FFEchoParam::TapLPFreq];
  tapLPFreq.mode = FBParamMode::Accurate;
  tapLPFreq.defaultText = std::to_string((int)FFMaxStateVariableFilterFreq);
  tapLPFreq.name = "Tap LP Freq";
  tapLPFreq.display = "Freq";
  tapLPFreq.slotCount = FFEchoTapCount;
  tapLPFreq.unit = "Hz";
  tapLPFreq.id = prefix + "{D8CA3B61-6335-4457-9A4F-71F5A912C0D7}";
  tapLPFreq.description = "Multi-Tap Delay Tap LP Frequency";
  tapLPFreq.type = FBParamType::Log2;
  tapLPFreq.Log2().Init(0.0f, FFMinStateVariableFilterFreq, FFMaxStateVariableFilterFreq);
  auto selectTapLPFreq = [](auto& module) { return &module.acc.tapLPFreq; };
  tapLPFreq.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapLPFreq);
  tapLPFreq.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapLPFreq);
  tapLPFreq.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapLPFreq);
  tapLPFreq.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapLPFreq);
  tapLPFreq.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapLPFreq);
  tapLPFreq.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn, (int)FFEchoParam::TapLPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0 && vs[3] != 0; });

  auto& tapLPRes = result->params[(int)FFEchoParam::TapLPRes];
  tapLPRes.mode = FBParamMode::Accurate;
  tapLPRes.defaultText = "0";
  tapLPRes.name = "Tap LP Reso";
  tapLPRes.display = "Reso";
  tapLPRes.slotCount = FFEchoTapCount;
  tapLPRes.unit = "%";
  tapLPRes.id = prefix + "{38991C7F-01FB-459B-9086-1F19E876D3CA}";
  tapLPRes.description = "Multi-Tap Delay Tap LP Resonance";
  tapLPRes.type = FBParamType::Identity;
  auto selectTapLPRes = [](auto& module) { return &module.acc.tapLPRes; };
  tapLPRes.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapLPRes);
  tapLPRes.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapLPRes);
  tapLPRes.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapLPRes);
  tapLPRes.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapLPRes);
  tapLPRes.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapLPRes);
  tapLPRes.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn, (int)FFEchoParam::TapLPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0 && vs[3] != 0; });

  auto& tapHPOn = result->params[(int)FFEchoParam::TapHPOn];
  tapHPOn.mode = FBParamMode::Block;
  tapHPOn.name = "Tap HP On";
  tapHPOn.display = "HPF";
  tapHPOn.slotCount = FFEchoTapCount;
  tapHPOn.defaultText = "Off";
  tapHPOn.id = prefix + "{B60F324E-6A6A-4E02-AA9E-2C6345E26F6A}";
  tapHPOn.description = "Multi-Tap Delay Tap HP On";
  tapHPOn.type = FBParamType::Boolean;
  auto selectTapHPOn = [](auto& module) { return &module.block.tapHPOn; };
  tapHPOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapHPOn);
  tapHPOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapHPOn);
  tapHPOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapHPOn);
  tapHPOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapHPOn);
  tapHPOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapHPOn);
  tapHPOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& tapHPFreq = result->params[(int)FFEchoParam::TapHPFreq];
  tapHPFreq.mode = FBParamMode::Accurate;
  tapHPFreq.defaultText = std::to_string((int)FFMinStateVariableFilterFreq);
  tapHPFreq.name = "Tap HP Freq";
  tapHPFreq.display = "Freq";
  tapHPFreq.slotCount = FFEchoTapCount;
  tapHPFreq.unit = "Hz";
  tapHPFreq.id = prefix + "{3B3F90D7-CAF0-45ED-8316-D21BE4508E05}";
  tapHPFreq.description = "Multi-Tap Delay Tap HP Frequency";
  tapHPFreq.type = FBParamType::Log2;
  tapHPFreq.Log2().Init(0.0f, FFMinStateVariableFilterFreq, FFMaxStateVariableFilterFreq);
  auto selectTapHPFreq = [](auto& module) { return &module.acc.tapHPFreq; };
  tapHPFreq.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapHPFreq);
  tapHPFreq.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapHPFreq);
  tapHPFreq.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapHPFreq);
  tapHPFreq.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapHPFreq);
  tapHPFreq.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapHPFreq);
  tapHPFreq.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn, (int)FFEchoParam::TapHPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0 && vs[3] != 0; });

  auto& tapHPRes = result->params[(int)FFEchoParam::TapHPRes];
  tapHPRes.mode = FBParamMode::Accurate;
  tapHPRes.defaultText = "0";
  tapHPRes.name = "Tap HP Reso";
  tapHPRes.display = "Reso";
  tapHPRes.slotCount = FFEchoTapCount;
  tapHPRes.unit = "%";
  tapHPRes.id = prefix + "{E8174982-FF15-4375-84BA-1C8AFBE8CF28}";
  tapHPRes.description = "Multi-Tap Delay Tap HP Resonance";
  tapHPRes.type = FBParamType::Identity;
  auto selectTapHPRes = [](auto& module) { return &module.acc.tapHPRes; };
  tapHPRes.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectTapHPRes);
  tapHPRes.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectTapHPRes);
  tapHPRes.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectTapHPRes);
  tapHPRes.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectTapHPRes);
  tapHPRes.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectTapHPRes);
  tapHPRes.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::TapsOn, (int)FFEchoParam::TapOn, (int)FFEchoParam::TapHPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0 && vs[3] != 0; });

  auto& feedbackOn = result->params[(int)FFEchoParam::FeedbackOn];
  feedbackOn.mode = FBParamMode::Block;
  feedbackOn.name = "Feedback On";
  feedbackOn.display = "Feedback";
  feedbackOn.slotCount = 1;
  feedbackOn.defaultText = "On";
  feedbackOn.id = prefix + "{E28CD2D5-59B4-4C77-830F-BC961239299C}";
  feedbackOn.description = "Feedback Delay Enabled";
  feedbackOn.type = FBParamType::Boolean;
  auto selectFeedbackOn = [](auto& module) { return &module.block.feedbackOn; };
  feedbackOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackOn);
  feedbackOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackOn);
  feedbackOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackOn);
  feedbackOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackOn);
  feedbackOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackOn);
  feedbackOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget }, [](auto const& vs) { return vs[0] != 0; });

  auto& feedbackMix = result->params[(int)FFEchoParam::FeedbackMix];
  feedbackMix.mode = FBParamMode::Accurate;
  feedbackMix.unit = "%";
  feedbackMix.defaultText = "33";
  feedbackMix.name = "Fdbk Mix";
  feedbackMix.display = "Mix";
  feedbackMix.slotCount = 1;
  feedbackMix.id = prefix + "{47D9FE5B-D161-4198-9AC2-44089966575E}";
  feedbackMix.description = "Feedback Delay Dry/Wet Mix";
  feedbackMix.type = FBParamType::Identity;
  auto selectFeedbackMix = [](auto& module) { return &module.acc.feedbackMix; };
  feedbackMix.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackMix);
  feedbackMix.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackMix);
  feedbackMix.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackMix);
  feedbackMix.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackMix);
  feedbackMix.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackMix);
  feedbackMix.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& feedbackXOver = result->params[(int)FFEchoParam::FeedbackXOver];
  feedbackXOver.unit = "%";
  feedbackXOver.mode = FBParamMode::Accurate;
  feedbackXOver.defaultText = "0";
  feedbackXOver.name = "Fdbk LRX";
  feedbackXOver.display = "LRX";
  feedbackXOver.slotCount = 1;
  feedbackXOver.id = prefix + "{C4D67CA6-41FE-4B54-8C2B-9C87F0DA6F0C}";
  feedbackXOver.description = "Feedback Delay Stereo Crossover";
  feedbackXOver.type = FBParamType::Identity;
  auto selectFeedbackXOver = [](auto& module) { return &module.acc.feedbackXOver; };
  feedbackXOver.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackXOver);
  feedbackXOver.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackXOver);
  feedbackXOver.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackXOver);
  feedbackXOver.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackXOver);
  feedbackXOver.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackXOver);
  feedbackXOver.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& feedbackAmount = result->params[(int)FFEchoParam::FeedbackAmount];
  feedbackAmount.unit = "%";
  feedbackAmount.mode = FBParamMode::Accurate;
  feedbackAmount.defaultText = "67";
  feedbackAmount.name = "Fdbk Amt";
  feedbackAmount.display = "Amt";
  feedbackAmount.slotCount = 1;
  feedbackAmount.id = prefix + "{56017DC9-4B7D-44A5-AB7C-B6158BA584C3}";
  feedbackAmount.description = "Feedback Delay Feedback Amount";
  feedbackAmount.type = FBParamType::Identity;
  auto selectFeedbackAmount = [](auto& module) { return &module.acc.feedbackAmount; };
  feedbackAmount.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackAmount);
  feedbackAmount.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackAmount);
  feedbackAmount.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackAmount);
  feedbackAmount.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackAmount);
  feedbackAmount.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackAmount);
  feedbackAmount.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& feedbackDelayTime = result->params[(int)FFEchoParam::FeedbackDelayTime];
  feedbackDelayTime.mode = FBParamMode::Accurate;
  feedbackDelayTime.defaultText = "0.375";
  feedbackDelayTime.display = "Delay";
  feedbackDelayTime.name = "Fdbk Dly Time";
  feedbackDelayTime.slotCount = 1;
  feedbackDelayTime.unit = "Sec";
  feedbackDelayTime.id = prefix + "{CBD0A273-5E74-460E-A327-5EE9EE1C6F49}";
  feedbackDelayTime.description = "Feedback Delay Length Time";
  feedbackDelayTime.type = FBParamType::Linear;
  feedbackDelayTime.Linear().max = 10.0f;
  feedbackDelayTime.Linear().min = 0.002f;
  feedbackDelayTime.Linear().editSkewFactor = 0.5f;
  auto selectFeedbackDelayTime = [](auto& module) { return &module.acc.feedbackDelayTime; };
  feedbackDelayTime.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackDelayTime);
  feedbackDelayTime.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackDelayTime);
  feedbackDelayTime.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackDelayTime);
  feedbackDelayTime.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackDelayTime);
  feedbackDelayTime.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackDelayTime);
  feedbackDelayTime.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] == 0; });
  feedbackDelayTime.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn, (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] == 0; });

  auto& feedbackDelayBars = result->params[(int)FFEchoParam::FeedbackDelayBars];
  feedbackDelayBars.mode = FBParamMode::Block;
  feedbackDelayBars.defaultText = "3/16";
  feedbackDelayBars.display = "Delay";
  feedbackDelayBars.name = "Fdbk Dly Bars";
  feedbackDelayBars.slotCount = 1;
  feedbackDelayBars.unit = "Bars";
  feedbackDelayBars.id = prefix + "{BAC85A14-5F60-4692-9D45-81AB29477F61}";
  feedbackDelayBars.description = "Feedback Delay Length Bars";
  feedbackDelayBars.type = FBParamType::Bars;
  feedbackDelayBars.Bars().items = MakeEchoBarsItems();
  auto selectFeedbackDelayBars = [](auto& module) { return &module.block.feedbackDelayBars; };
  feedbackDelayBars.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackDelayBars);
  feedbackDelayBars.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackDelayBars);
  feedbackDelayBars.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackDelayBars);
  feedbackDelayBars.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackDelayBars);
  feedbackDelayBars.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackDelayBars);
  feedbackDelayBars.dependencies.visible.audio.WhenSimple({ (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0; });
  feedbackDelayBars.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn, (int)FFEchoParam::Sync }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });
  
  auto& feedbackModRate = result->params[(int)FFEchoParam::FeedbackModRate];
  feedbackModRate.mode = FBParamMode::Accurate;
  feedbackModRate.defaultText = "1";
  feedbackModRate.name = "Fdbk Mod Rate";
  feedbackModRate.display = "Mod Rate";
  feedbackModRate.slotCount = 1;
  feedbackModRate.unit = "Hz";
  feedbackModRate.id = prefix + "{640B47FC-7506-4853-93E0-2C628F8BF3D8}";
  feedbackModRate.description = "Feedback Delay Length Modulation Rate";
  feedbackModRate.type = FBParamType::Linear;
  feedbackModRate.Linear().min = 0.05f;
  feedbackModRate.Linear().max = 5.0f;
  auto selectFeedbackModRate = [](auto& module) { return &module.acc.feedbackModRate; };
  feedbackModRate.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackModRate);
  feedbackModRate.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackModRate);
  feedbackModRate.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackModRate);
  feedbackModRate.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackModRate);
  feedbackModRate.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackModRate);
  feedbackModRate.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& feedbackModAmt = result->params[(int)FFEchoParam::FeedbackModAmt];
  feedbackModAmt.unit = "Ms";
  feedbackModAmt.mode = FBParamMode::Accurate;
  feedbackModAmt.defaultText = "0";
  feedbackModAmt.name = "Fdbk Mod Amt";
  feedbackModAmt.display = "Mod Amt";
  feedbackModAmt.slotCount = 1;
  feedbackModAmt.id = prefix + "{686BE077-623D-4B14-94A2-F708139F8535}";
  feedbackModAmt.description = "Feedback Delay Length Modulation Amount";
  feedbackModAmt.type = FBParamType::Linear;
  feedbackModAmt.Linear().min = 0.0f;
  feedbackModAmt.Linear().max = 0.002f;
  feedbackModAmt.Linear().displayMultiplier = 1000.0f;
  auto selectFeedbackModAmt = [](auto& module) { return &module.acc.feedbackModAmt; };
  feedbackModAmt.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackModAmt);
  feedbackModAmt.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackModAmt);
  feedbackModAmt.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackModAmt);
  feedbackModAmt.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackModAmt);
  feedbackModAmt.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackModAmt);
  feedbackModAmt.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });
  
  auto& feedbackLPOn = result->params[(int)FFEchoParam::FeedbackLPOn];
  feedbackLPOn.mode = FBParamMode::Block;
  feedbackLPOn.name = "Fdbk LP On";
  feedbackLPOn.display = "LPF";
  feedbackLPOn.slotCount = 1;
  feedbackLPOn.defaultText = "Off";
  feedbackLPOn.id = prefix + "{CE69D29E-65D9-4B4B-AF76-16AAD3DC912F}";
  feedbackLPOn.description = "Feedback Delay LP On";
  feedbackLPOn.type = FBParamType::Boolean;
  auto selectFeedbackLPOn = [](auto& module) { return &module.block.feedbackLPOn; };
  feedbackLPOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackLPOn);
  feedbackLPOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackLPOn);
  feedbackLPOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackLPOn);
  feedbackLPOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackLPOn);
  feedbackLPOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackLPOn);
  feedbackLPOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& feedbackLPFreq = result->params[(int)FFEchoParam::FeedbackLPFreq];
  feedbackLPFreq.mode = FBParamMode::Accurate;
  feedbackLPFreq.defaultText = std::to_string((int)FFMaxStateVariableFilterFreq);
  feedbackLPFreq.name = "Fdbk LP Freq";
  feedbackLPFreq.display = "Freq";
  feedbackLPFreq.slotCount = 1;
  feedbackLPFreq.unit = "Hz";
  feedbackLPFreq.id = prefix + "{E4D8EB30-BF2A-4935-AE14-053F6CF9C446}";
  feedbackLPFreq.description = "Feedback Delay LP Frequency";
  feedbackLPFreq.type = FBParamType::Log2;
  feedbackLPFreq.Log2().Init(0.0f, FFMinStateVariableFilterFreq, FFMaxStateVariableFilterFreq);
  auto selectFeedbackLPFreq = [](auto& module) { return &module.acc.feedbackLPFreq; };
  feedbackLPFreq.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackLPFreq);
  feedbackLPFreq.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackLPFreq);
  feedbackLPFreq.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackLPFreq);
  feedbackLPFreq.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackLPFreq);
  feedbackLPFreq.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackLPFreq);
  feedbackLPFreq.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn, (int)FFEchoParam::FeedbackLPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& feedbackLPRes = result->params[(int)FFEchoParam::FeedbackLPRes];
  feedbackLPRes.mode = FBParamMode::Accurate;
  feedbackLPRes.defaultText = "0";
  feedbackLPRes.name = "Fdbk LP Reso";
  feedbackLPRes.display = "Reso";
  feedbackLPRes.slotCount = 1;
  feedbackLPRes.unit = "%";
  feedbackLPRes.id = prefix + "{178C853C-F11C-45C6-A8D3-D62FFA202D9E}";
  feedbackLPRes.description = "Feedback Delay LP Resonance";
  feedbackLPRes.type = FBParamType::Identity;
  auto selectFeedbackLPRes = [](auto& module) { return &module.acc.feedbackLPRes; };
  feedbackLPRes.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackLPRes);
  feedbackLPRes.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackLPRes);
  feedbackLPRes.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackLPRes);
  feedbackLPRes.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackLPRes);
  feedbackLPRes.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackLPRes);
  feedbackLPRes.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn, (int)FFEchoParam::FeedbackLPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& feedbackHPOn = result->params[(int)FFEchoParam::FeedbackHPOn];
  feedbackHPOn.mode = FBParamMode::Block;
  feedbackHPOn.name = "Fdbk HP On";
  feedbackHPOn.display = "HPF";
  feedbackHPOn.slotCount = 1;
  feedbackHPOn.defaultText = "Off";
  feedbackHPOn.id = prefix + "{3A9398F7-38C2-4C3A-9F8A-33C1FBFE75D7}";
  feedbackHPOn.description = "Feedback Delay HP On";
  feedbackHPOn.type = FBParamType::Boolean;
  auto selectFeedbackHPOn = [](auto& module) { return &module.block.feedbackHPOn; };
  feedbackHPOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackHPOn);
  feedbackHPOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackHPOn);
  feedbackHPOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackHPOn);
  feedbackHPOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackHPOn);
  feedbackHPOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackHPOn);
  feedbackHPOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });
  
  auto& feedbackHPFreq = result->params[(int)FFEchoParam::FeedbackHPFreq];
  feedbackHPFreq.mode = FBParamMode::Accurate;
  feedbackHPFreq.defaultText = std::to_string((int)FFMinStateVariableFilterFreq);
  feedbackHPFreq.name = "Fdbk HP Freq";
  feedbackHPFreq.display = "Freq";
  feedbackHPFreq.slotCount = 1;
  feedbackHPFreq.unit = "Hz";
  feedbackHPFreq.id = prefix + "{FE81A57D-1D98-4D3D-B563-8A63B099DB99}";
  feedbackHPFreq.description = "Feedback Delay HP Frequency";
  feedbackHPFreq.type = FBParamType::Log2;
  feedbackHPFreq.Log2().Init(0.0f, FFMinStateVariableFilterFreq, FFMaxStateVariableFilterFreq);
  auto selectFeedbackHPFreq = [](auto& module) { return &module.acc.feedbackHPFreq; };
  feedbackHPFreq.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackHPFreq);
  feedbackHPFreq.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackHPFreq);
  feedbackHPFreq.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackHPFreq);
  feedbackHPFreq.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackHPFreq);
  feedbackHPFreq.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackHPFreq);
  feedbackHPFreq.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn, (int)FFEchoParam::FeedbackHPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& feedbackHPRes = result->params[(int)FFEchoParam::FeedbackHPRes];
  feedbackHPRes.mode = FBParamMode::Accurate;
  feedbackHPRes.defaultText = "0";
  feedbackHPRes.name = "Fdbk HP Reso";
  feedbackHPRes.display = "Reso";
  feedbackHPRes.slotCount = 1;
  feedbackHPRes.unit = "%";
  feedbackHPRes.id = prefix + "{FD6F1412-EE09-4A50-835E-A8051AC39411}";
  feedbackHPRes.description = "Feedback Delay HP Resonance";
  feedbackHPRes.type = FBParamType::Identity;
  auto selectFeedbackHPRes = [](auto& module) { return &module.acc.feedbackHPRes; };
  feedbackHPRes.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectFeedbackHPRes);
  feedbackHPRes.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectFeedbackHPRes);
  feedbackHPRes.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectFeedbackHPRes);
  feedbackHPRes.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectFeedbackHPRes);
  feedbackHPRes.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectFeedbackHPRes);
  feedbackHPRes.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::FeedbackOn, (int)FFEchoParam::FeedbackHPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& reverbOn = result->params[(int)FFEchoParam::ReverbOn];
  reverbOn.mode = FBParamMode::Block;
  reverbOn.name = "Reverb On";
  reverbOn.display = "Reverb";
  reverbOn.slotCount = 1;
  reverbOn.defaultText = "Off";
  reverbOn.id = prefix + "{935D11F3-1131-40DE-81E5-FC3DCDCBAE73}";
  reverbOn.description = "Reverb Enabled";
  reverbOn.type = FBParamType::Boolean;
  auto selectReverbOn = [](auto& module) { return &module.block.reverbOn; };
  reverbOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbOn);
  reverbOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbOn);
  reverbOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbOn);
  reverbOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbOn);
  reverbOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbOn);
  reverbOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget }, [](auto const& vs) { return vs[0] != 0; });

  auto& reverbMix = result->params[(int)FFEchoParam::ReverbMix];
  reverbMix.mode = FBParamMode::Accurate;
  reverbMix.unit = "%";
  reverbMix.defaultText = "33";
  reverbMix.name = "Rvrb Mix";
  reverbMix.display = "Mix";
  reverbMix.slotCount = 1;
  reverbMix.id = prefix + "{D40CAAA2-186D-4296-BE87-7DFCCA33C4AF}";
  reverbMix.description = "Reverb Dry/Wet Mix";
  reverbMix.type = FBParamType::Identity;
  auto selectReverbMix = [](auto& module) { return &module.acc.reverbMix; };
  reverbMix.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbMix);
  reverbMix.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbMix);
  reverbMix.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbMix);
  reverbMix.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbMix);
  reverbMix.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbMix);
  reverbMix.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbXOver = result->params[(int)FFEchoParam::ReverbXOver];
  reverbXOver.unit = "%";
  reverbXOver.mode = FBParamMode::Accurate;
  reverbXOver.defaultText = "0";
  reverbXOver.name = "Rvrb LRX";
  reverbXOver.display = "LRX";
  reverbXOver.slotCount = 1;
  reverbXOver.id = prefix + "{F31A5809-1558-4B9C-A953-EAC108530E3E}";
  reverbXOver.description = "Reverb Stereo Crossover";
  reverbXOver.type = FBParamType::Identity;
  auto selectReverbXOver = [](auto& module) { return &module.acc.reverbXOver; };
  reverbXOver.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbXOver);
  reverbXOver.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbXOver);
  reverbXOver.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbXOver);
  reverbXOver.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbXOver);
  reverbXOver.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbXOver);
  reverbXOver.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbAPF = result->params[(int)FFEchoParam::ReverbAPF];
  reverbAPF.unit = "%";
  reverbAPF.mode = FBParamMode::Accurate;
  reverbAPF.defaultText = "50";
  reverbAPF.name = "Rvrb APF";
  reverbAPF.display = "APF";
  reverbAPF.slotCount = 1;
  reverbAPF.id = prefix + "{3D12C8EF-6891-4980-8BAD-33E74AD79298}";
  reverbAPF.description = "Reverb Allpass Filter";
  reverbAPF.type = FBParamType::Identity;
  auto selectReverbAPF = [](auto& module) { return &module.acc.reverbAPF; };
  reverbAPF.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbAPF);
  reverbAPF.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbAPF);
  reverbAPF.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbAPF);
  reverbAPF.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbAPF);
  reverbAPF.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbAPF);
  reverbAPF.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbDamp = result->params[(int)FFEchoParam::ReverbDamp];
  reverbDamp.unit = "%";
  reverbDamp.mode = FBParamMode::Accurate;
  reverbDamp.defaultText = "50";
  reverbDamp.name = "Rvrb Damp";
  reverbDamp.display = "Damp";
  reverbDamp.slotCount = 1;
  reverbDamp.id = prefix + "{5E33AA4C-F65E-432A-9DCB-E67F4AF46770}";
  reverbDamp.description = "Reverb Damping Factor";
  reverbDamp.type = FBParamType::Identity;
  auto selectReverbDamp = [](auto& module) { return &module.acc.reverbDamp; };
  reverbDamp.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbDamp);
  reverbDamp.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbDamp);
  reverbDamp.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbDamp);
  reverbDamp.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbDamp);
  reverbDamp.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbDamp);
  reverbDamp.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbSize = result->params[(int)FFEchoParam::ReverbSize];
  reverbSize.unit = "%";
  reverbSize.mode = FBParamMode::Accurate;
  reverbSize.defaultText = "50";
  reverbSize.name = "Rvrb Size";
  reverbSize.display = "Size";
  reverbSize.slotCount = 1;
  reverbSize.id = prefix + "{2B4B1255-6875-49B3-B52D-CC9711C6D7A4}";
  reverbSize.description = "Reverb Room Size";
  reverbSize.type = FBParamType::Identity;
  auto selectReverbSize = [](auto& module) { return &module.acc.reverbSize; };
  reverbSize.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbSize);
  reverbSize.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbSize);
  reverbSize.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbSize);
  reverbSize.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbSize);
  reverbSize.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbSize);
  reverbSize.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbLPOn = result->params[(int)FFEchoParam::ReverbLPOn];
  reverbLPOn.mode = FBParamMode::Block;
  reverbLPOn.name = "Rvrb LP On";
  reverbLPOn.display = "LPF";
  reverbLPOn.slotCount = 1;
  reverbLPOn.defaultText = "Off";
  reverbLPOn.id = prefix + "{BDB27A94-D5D0-44F6-8DBE-D98C70CFBD0D}";
  reverbLPOn.description = "Reverb LP On";
  reverbLPOn.type = FBParamType::Boolean;
  auto selectReverbLPOn = [](auto& module) { return &module.block.reverbLPOn; };
  reverbLPOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbLPOn);
  reverbLPOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbLPOn);
  reverbLPOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbLPOn);
  reverbLPOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbLPOn);
  reverbLPOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbLPOn);
  reverbLPOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbLPFreq = result->params[(int)FFEchoParam::ReverbLPFreq];
  reverbLPFreq.mode = FBParamMode::Accurate;
  reverbLPFreq.defaultText = std::to_string((int)FFMaxStateVariableFilterFreq);
  reverbLPFreq.name = "Rvrb LP Freq";
  reverbLPFreq.display = "Freq";
  reverbLPFreq.slotCount = 1;
  reverbLPFreq.unit = "Hz";
  reverbLPFreq.id = prefix + "{9B215206-8C8A-4F37-9F54-60EF7AAA67E1}";
  reverbLPFreq.description = "Reverb LP Frequency";
  reverbLPFreq.type = FBParamType::Log2;
  reverbLPFreq.Log2().Init(0.0f, FFMinStateVariableFilterFreq, FFMaxStateVariableFilterFreq);
  auto selectReverbLPFreq = [](auto& module) { return &module.acc.reverbLPFreq; };
  reverbLPFreq.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbLPFreq);
  reverbLPFreq.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbLPFreq);
  reverbLPFreq.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbLPFreq);
  reverbLPFreq.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbLPFreq);
  reverbLPFreq.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbLPFreq);
  reverbLPFreq.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn, (int)FFEchoParam::ReverbLPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& reverbLPRes = result->params[(int)FFEchoParam::ReverbLPRes];
  reverbLPRes.mode = FBParamMode::Accurate;
  reverbLPRes.defaultText = "0";
  reverbLPRes.name = "Rvrb LP Reso";
  reverbLPRes.display = "Reso";
  reverbLPRes.slotCount = 1;
  reverbLPRes.unit = "%";
  reverbLPRes.id = prefix + "{94A61E63-8CEA-48B0-A2C1-AE170F8812D7}";
  reverbLPRes.description = "Reverb LP Resonance";
  reverbLPRes.type = FBParamType::Identity;
  auto selectReverbLPRes = [](auto& module) { return &module.acc.reverbLPRes; };
  reverbLPRes.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbLPRes);
  reverbLPRes.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbLPRes);
  reverbLPRes.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbLPRes);
  reverbLPRes.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbLPRes);
  reverbLPRes.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbLPRes);
  reverbLPRes.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn, (int)FFEchoParam::ReverbLPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& reverbHPOn = result->params[(int)FFEchoParam::ReverbHPOn];
  reverbHPOn.mode = FBParamMode::Block;
  reverbHPOn.name = "Rvrb HP On";
  reverbHPOn.display = "HPF";
  reverbHPOn.slotCount = 1;
  reverbHPOn.defaultText = "Off";
  reverbHPOn.id = prefix + "{D4C2AF4D-98C2-4A3B-9534-6C61FE2E5CA8}";
  reverbHPOn.description = "Reverb HP On";
  reverbHPOn.type = FBParamType::Boolean;
  auto selectReverbHPOn = [](auto& module) { return &module.block.reverbHPOn; };
  reverbHPOn.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbHPOn);
  reverbHPOn.globalBlockProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbHPOn);
  reverbHPOn.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbHPOn);
  reverbHPOn.voiceBlockProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbHPOn);
  reverbHPOn.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbHPOn);
  reverbHPOn.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0; });

  auto& reverbHPFreq = result->params[(int)FFEchoParam::ReverbHPFreq];
  reverbHPFreq.mode = FBParamMode::Accurate;
  reverbHPFreq.defaultText = std::to_string((int)FFMinStateVariableFilterFreq);
  reverbHPFreq.name = "Rvrb HP Freq";
  reverbHPFreq.display = "Freq";
  reverbHPFreq.slotCount = 1;
  reverbHPFreq.unit = "Hz";
  reverbHPFreq.id = prefix + "{1CB4ACC6-1EA4-4693-B4D5-D93A73E1E01B}";
  reverbHPFreq.description = "Reverb HP Frequency";
  reverbHPFreq.type = FBParamType::Log2;
  reverbHPFreq.Log2().Init(0.0f, FFMinStateVariableFilterFreq, FFMaxStateVariableFilterFreq);
  auto selectReverbHPFreq = [](auto& module) { return &module.acc.reverbHPFreq; };
  reverbHPFreq.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbHPFreq);
  reverbHPFreq.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbHPFreq);
  reverbHPFreq.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbHPFreq);
  reverbHPFreq.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbHPFreq);
  reverbHPFreq.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbHPFreq);
  reverbHPFreq.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn, (int)FFEchoParam::ReverbHPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });

  auto& reverbHPRes = result->params[(int)FFEchoParam::ReverbHPRes];
  reverbHPRes.mode = FBParamMode::Accurate;
  reverbHPRes.defaultText = "0";
  reverbHPRes.name = "Rvrb HP Reso";
  reverbHPRes.display = "Reso";
  reverbHPRes.slotCount = 1;
  reverbHPRes.unit = "%";
  reverbHPRes.id = prefix + "{AE3A50D6-187E-4C20-84DF-C9311103950C}";
  reverbHPRes.description = "Reverb HP Resonance";
  reverbHPRes.type = FBParamType::Identity;
  auto selectReverbHPRes = [](auto& module) { return &module.acc.reverbHPRes; };
  reverbHPRes.scalarAddr = FFSelectDualScalarParamAddr(global, selectGlobalModule, selectVoiceModule, selectReverbHPRes);
  reverbHPRes.globalAccProcAddr = FFSelectProcParamAddr(selectGlobalModule, selectReverbHPRes);
  reverbHPRes.globalExchangeAddr = FFSelectExchangeParamAddr(selectGlobalModule, selectReverbHPRes);
  reverbHPRes.voiceAccProcAddr = FFSelectProcParamAddr(selectVoiceModule, selectReverbHPRes);
  reverbHPRes.voiceExchangeAddr = FFSelectExchangeParamAddr(selectVoiceModule, selectReverbHPRes);
  reverbHPRes.dependencies.enabled.audio.WhenSimple({ (int)FFEchoParam::VTargetOrGTarget, (int)FFEchoParam::ReverbOn, (int)FFEchoParam::ReverbHPOn }, [](auto const& vs) { return vs[0] != 0 && vs[1] != 0 && vs[2] != 0; });
  
  return result;
}