#include <firefly_base_clap/FBCLAPPlugin.hpp>
#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/gui/glue/FBPlugGUIContext.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/dsp/host/FBHostProcessor.hpp>

#include <clap/helpers/plugin.hxx>

using namespace juce;

static bool CLAP_ABI
ContextMenuBuilderAddItem(
  clap_context_menu_builder const* builder,
  clap_context_menu_item_kind_t kind,
  void const* data)
{
  FBHostContextMenuItem item = {};
  item.separator = kind == CLAP_CONTEXT_MENU_ITEM_SEPARATOR;
  item.subMenuEnd = kind == CLAP_CONTEXT_MENU_ITEM_END_SUBMENU;
  item.subMenuStart = kind == CLAP_CONTEXT_MENU_ITEM_BEGIN_SUBMENU;
  if (kind == CLAP_CONTEXT_MENU_ITEM_TITLE)
  {
    auto title = static_cast<clap_context_menu_item_title const*>(data);
    item.name = title->title;
    item.enabled = title->is_enabled;
  }
  else if (kind == CLAP_CONTEXT_MENU_ITEM_ENTRY)
  {
    auto entry = static_cast<clap_context_menu_entry const*>(data);
    item.name = entry->label;
    item.hostTag = entry->action_id;
    item.enabled = entry->is_enabled;
  }
  else if (kind == CLAP_CONTEXT_MENU_ITEM_CHECK_ENTRY)
  {
    auto check = static_cast<clap_context_menu_check_entry const*>(data);
    item.name = check->label;
    item.hostTag = check->action_id;
    item.enabled = check->is_enabled;
    item.checked = check->is_checked;
  }
  else if (kind == CLAP_CONTEXT_MENU_ITEM_BEGIN_SUBMENU)
  {
    auto begin = static_cast<clap_context_menu_submenu const*>(data);
    item.name = begin->label;
    item.enabled = begin->is_enabled;
  }
  static_cast<std::vector<FBHostContextMenuItem>*>(builder->ctx)->push_back(item);
  return true;
}

void 
FBCLAPPlugin::OnReceivedExchangeFromDSP()
{
  if(_gui)
    _gui->UpdateExchangeState();
}

void
FBCLAPPlugin::timerCallback()
{
  FBHostContext::timerCallback();
  FBWithLogException([this]()
  {
    FBCLAPSyncToMainEvent event = {};
    while (_audioToMainEvents.try_dequeue(event))
    {
      *_editState->Params()[event.paramIndex] = event.normalized;
      if (_gui)
        _gui->SetAudioParamNormalizedFromHost(event.paramIndex, event.normalized);
    }
  });
}

void 
FBCLAPPlugin::NotifyHostOfParamNameChangesOnly()
{
  _host.paramsRescan(CLAP_PARAM_RESCAN_INFO);
  if (_gui)
    _gui->RequestRepaint();
}

void
FBCLAPPlugin::NotifyHostOfBulkUpdateAndParamNameChanges()
{
  _host.paramsRescan(CLAP_PARAM_RESCAN_VALUES | CLAP_PARAM_RESCAN_INFO);
  if (_gui)
    _gui->RequestRepaint();
}

void 
FBCLAPPlugin::BulkUpdateAudioParamsToGUI(FBScalarStateContainer const& audioParams, bool patchOnly)
{
  for (int p = 0; p < audioParams.Params().size(); p++)
    if (!patchOnly || Topo()->audio.params[p].static_.storeInPatch)
    {
      *_editState->Params()[p] = *audioParams.Params()[p];
      if (_gui)
        _gui->SetAudioParamNormalizedFromHost(p, *audioParams.Params()[p]);
    }
  if (_host.canUseParams())
    _host.paramsRequestFlush();
}

void
FBCLAPPlugin::ClearAudioParamNameOverrides()
{
  _audioParamNameOverridesByIndex.clear();
}

void
FBCLAPPlugin::ClearAudioParamNameOverride(int index)
{
  _audioParamNameOverridesByIndex.erase(index);
}

void
FBCLAPPlugin::SetAudioParamNameOverride(int index, std::string const& name)
{
  _audioParamNameOverridesByIndex[index] = name;
}

bool 
FBCLAPPlugin::GetAudioParamNameOverride(int index, std::string& name) const
{
  auto iter = _audioParamNameOverridesByIndex.find(index);
  if (iter == _audioParamNameOverridesByIndex.end())
    return false;
  name = iter->second;
  return true;
}

double
FBCLAPPlugin::GetAudioParamNormalized(int index) const
{
  return *_editState->Params()[index];
}

void
FBCLAPPlugin::DoEndAudioParamChange(int index)
{
  auto event = FBMakeSyncToAudioEvent(FBCLAPSyncEventType::EndChange, index, 0.0f);
  _mainToAudioEvents.enqueue(event);
  if (_host.canUseParams())
    _host.paramsRequestFlush();
}

void
FBCLAPPlugin::DoBeginAudioParamChange(int index)
{
  auto event = FBMakeSyncToAudioEvent(FBCLAPSyncEventType::BeginChange, index, 0.0f);
  _mainToAudioEvents.enqueue(event);
  if (_host.canUseParams())
    _host.paramsRequestFlush();
}

void
FBCLAPPlugin::DoPerformAudioParamEdit(int index, double normalized)
{
  *_editState->Params()[index] = normalized;
  auto event = FBMakeSyncToAudioEvent(FBCLAPSyncEventType::PerformEdit, index, normalized);
  _mainToAudioEvents.enqueue(event);
  if (_gui)
    _gui->SetAudioParamNormalizedFromHost(index, normalized);
  if (_host.canUseParams())
    _host.paramsRequestFlush();
}

std::vector<FBHostContextMenuItem>
FBCLAPPlugin::MakeAudioParamContextMenu(int index)
{
  std::vector<FBHostContextMenuItem> items;
  if (!MakeAudioParamContextMenu(index, items))
    return {};
  return items;
}

void
FBCLAPPlugin::AudioParamContextMenuClicked(int paramIndex, int juceTag)
{
  FBWithLogException([this, paramIndex, juceTag]()
  {
    std::vector<FBHostContextMenuItem> items;
    auto target = MakeAudioParamContextMenu(paramIndex, items);
    if (target && juceTag > 0 && juceTag <= items.size())
      _host.contextMenuPerform(target.get(), items[juceTag - 1].hostTag);
  });
}

std::unique_ptr<clap_context_menu_target>
FBCLAPPlugin::MakeAudioParamContextMenu(int index, std::vector<FBHostContextMenuItem>& items)
{
  return FBWithLogException([this, index, &items]()
  {
    if (!_host.canUseContextMenu())
      return std::unique_ptr<clap_context_menu_target>();

    clap_context_menu_builder builder;
    builder.ctx = &items;
    builder.add_item = ContextMenuBuilderAddItem;
    builder.supports = [](auto, auto) { return true; };

    auto result = std::make_unique<clap_context_menu_target>();
    result->id = Topo()->audio.params[index].tag;
    result->kind = CLAP_CONTEXT_MENU_TARGET_KIND_PARAM;
    // bitwig returns false
    _host.contextMenuPopulate(result.get(), &builder);
    return result;
  });
}