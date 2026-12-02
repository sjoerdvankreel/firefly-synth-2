#include <firefly_base/base/state/main/FBUndoStateContainer.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>
#include <firefly_base/base/shared/FBHostContext.hpp>

static void
SwapContextForItem(
  FBHostContext* hostContext,
  FBUndoItem& item)
{
  FBScalarStateContainer tempState(*hostContext->Topo());
  tempState.CopyFrom(hostContext, false);
  auto tempParamNameOverrides = hostContext->GetAudioParamNameOverrides();
  hostContext->BulkUpdateAudioParamsToGUI(item.state, false);
  hostContext->SetAudioParamNameOverrides(item.paramNameOverrides);
  hostContext->PushProcStateToDSP();
  item.state.CopyFrom(hostContext->Topo(), tempState, false);
  item.paramNameOverrides = tempParamNameOverrides;
  std::string tempName(hostContext->PatchName());
  hostContext->SetPatchName(item.patchName);
  item.patchName = tempName;
}

FBUndoStateContainer::
FBUndoStateContainer(FBHostContext* hostContext):
_hostContext(hostContext) {}

void
FBUndoStateContainer::Clear()
{
  _items.clear();
  _position = 0;
}

void 
FBUndoStateContainer::Undo()
{
  if (!CanUndo())
    return;
  SwapContextForItem(_hostContext, _items[_position - 1]);
  _hostContext->NotifyHostOfBulkUpdateAndParamNameChanges();
  _position--;
}

void 
FBUndoStateContainer::Redo()
{
  if (!CanRedo())
    return;
  SwapContextForItem(_hostContext, _items[_position]);
  _hostContext->NotifyHostOfBulkUpdateAndParamNameChanges();
  _position++;
}

void 
FBUndoStateContainer::Snapshot(std::string const& action)
{
  _items.erase(_items.begin() + _position, _items.end());
  FBUndoItem item(*_hostContext->Topo());
  item.action = action;
  item.state.CopyFrom(_hostContext, false);
  item.paramNameOverrides = _hostContext->GetAudioParamNameOverrides();
  item.patchName = _hostContext->PatchName();
  _items.push_back(std::move(item));
  while (_items.size() > _hostContext->Topo()->static_->maxUndoSize)
    _items.erase(_items.begin());
  _position = (int)_items.size();
}