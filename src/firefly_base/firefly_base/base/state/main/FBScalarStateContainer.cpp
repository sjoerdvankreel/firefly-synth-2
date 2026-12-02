#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>
#include <firefly_base/base/state/proc/FBProcStateContainer.hpp>
#include <firefly_base/base/state/main/FBScalarStateContainer.hpp>

#include <set>

FBScalarStateContainer::
FBScalarStateContainer(FBScalarStateContainer&& rhs) noexcept:
_params(std::move(rhs._params)),
_rawState(rhs._rawState),
_freeRawState(rhs._freeRawState)
{
  rhs._rawState = nullptr;
}

FBScalarStateContainer&
FBScalarStateContainer::operator=(FBScalarStateContainer&& rhs) noexcept
{
  if (this == &rhs)
    return *this;
  if (_rawState != nullptr)
    _freeRawState(_rawState);
  _params = std::move(rhs._params);
  _rawState = rhs._rawState;
  _freeRawState = rhs._freeRawState;
  rhs._rawState = nullptr;
  return *this;
}

FBScalarStateContainer::
FBScalarStateContainer(FBRuntimeTopo const& topo):
_params(),
_rawState(topo.static_->allocRawScalarState()),
_freeRawState(topo.static_->freeRawScalarState)
{
  for (int p = 0; p < topo.audio.params.size(); p++)
    _params.push_back(
      topo.audio.params[p].static_.scalarAddr(
        topo.audio.params[p].topoIndices.module.slot,
        topo.audio.params[p].topoIndices.param.slot, _rawState));
  for (int p = 0; p < _params.size(); p++)
    *_params[p] = topo.audio.params[p].DefaultNormalizedByText();
#ifndef NDEBUG
  std::set<double*> uniquePtrs(_params.begin(), _params.end());
  FB_ASSERT(uniquePtrs.size() == _params.size());
#endif
}

void 
FBScalarStateContainer::CopyTo(FBHostContext* context, bool patchOnly) const
{
  for (int p = 0; p < Params().size(); p++)
    if(!patchOnly || context->Topo()->audio.params[p].static_.storeInPatch)
      context->PerformImmediateAudioParamEdit(p, *Params()[p]);
}

void 
FBScalarStateContainer::CopyFrom(FBHostContext const* context, bool patchOnly)
{
  for (int p = 0; p < Params().size(); p++)
    if (!patchOnly || context->Topo()->audio.params[p].static_.storeInPatch)
      *Params()[p] = context->GetAudioParamNormalized(p);
}

void
FBScalarStateContainer::CopyFrom(FBRuntimeTopo const* topo, FBProcStateContainer const& proc, bool patchOnly)
{
  for (int p = 0; p < Params().size(); p++)
    if (!patchOnly || topo->audio.params[p].static_.storeInPatch)
      *Params()[p] = proc.Params()[p].Value();
}

void 
FBScalarStateContainer::CopyFrom(FBRuntimeTopo const* topo, FBScalarStateContainer const& scalar, bool patchOnly)
{
  for (int p = 0; p < Params().size(); p++)
    if (!patchOnly || topo->audio.params[p].static_.storeInPatch)
      *Params()[p] = *scalar.Params()[p];
}