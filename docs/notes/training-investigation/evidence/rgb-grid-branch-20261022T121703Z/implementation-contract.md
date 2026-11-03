# Approved goal
Implement and prove an opt-in full-image RGB-grid parameter-VJP worker on two RTX 3060s using Vulkan. CUDA forbidden. User explicitly selected Implement and prove the candidate after the bounded gate was presented. No timed training campaign, quality run, threshold change, default change, commit, push or PR. Parent owns execution. Each writer MUST read spirula-validation skill, MUST skip builds/tests/formatters while implementing, MUST NOT spawn children.

# Location and preservation
Worktree: <HOST_PATH> Base9c56cfb9. Existing uncommitted Gate0/Gate2b source changes are intentional and preserved. Worktree's current source, cmake and relevant docs were copied to this artifact root baseline/ BEFORE writers. Main checkout untouched. Artifact root <HOST_PATH> approved-packet proposal is approval-packet.json. All6 protected-input hashes passed; both GPUs idle;93.92GiB Cfree, reserve8GiB growth and10GiBremaining. One process/GPU. Private paths only in private artifacts, never public docs.

# Source and mathematical boundary
Protected source <HOST_PATH> Capacity1M, source10000, horizon30000, fixed input8472880², stagedPPISP, active appearance/topology/nativeoptimizers. dataset <HOST_PATH> A uuid:6fd345f7412111720f865c1655e51660, B uuid:94f229c65f9bdd9e1ca44b33fd0e4ed9. Driver617.14.
EngineBilagrid.cpp324-359 saves current rendered pre-grid RGB by alias.495-575 calls bilagrid PPISP v1 with same incoming/outgoing RGBgrad pointer. Kernel Bilagrid.cpp619-692 independently computes gridVJP thenRGBVJP; shaderppisp365-644 no dependence betweenoutputs. Existing v1 publiccall with nullv_rgb already grid-only. Need RGB-only helper. B computes ONLY nativeparameter-grid VJP; A computes RGBVJP→PPISP/etc→raster/projection backward. A owns ALL optimizers, regularizers, topology, checkpoints. JOIN BEFORE FIRST OPTIMIZER, not only laterbilagrid optimizer, and before ANY diagnostic gradientobserver. Worker never runsTV oroptimizers. Raw incomingcotangent already includesglobalnormalization.
Actual checkpoint state.json: RGBtypeppisp,L8,H16,W16,C9,value_bits16,optim_bits8,use_adagrad1. Singleview gridvalue bytes36864, bounds576, result73728. Two floatRGBimages199065600 bytes. Existing ImageStripExecutor.cpp629-632 and943 compact currentcamera q16+bounds tozero with256cellalignment. Reuse indexing/codec, no new packing/compression. Nativev2/selector policy must not silently be made slower; initial branch admits v1 only and must refuse unsupported/multipass/B1/B2/strip overlap before any update. Fullview, not crops.

# Runtime facts
Vulkaninfo executed exit0. EachGPU group1device; family0 graphics/compute/transfer16queues, family1transfer-only2queues, family2compute/transfer8queues. Host-memory extension+4096alignment advertised, not actual import tested. No peer/import path assumed.
ExistingContext createsONE computequeue; broadRuntime barriers COMPUTE|TRANSFER→COMPUTE|TRANSFER serialize samequeue GPUcopy/compute. PinnedAsyncReadout supportsCPU enqueue, not independentGPUoverlap. Need isolatedtransferlane, NOT globalbarrier loosening or multi-context refactor.
Snapshot copies must own GPU+host backing, no asynchronous borrow ofnativepool aliases. Producer compute stream must D2Dsnapshot then signal mainproducer timeline. Dedicatedtransferqueue waitsproducer ticket and copiesowned concurrent-family snapshot tohost, signals SEPARATEcompletiontimeline. Never signal currentsharedmainTimeline from independentqueue: outofordersignals would incorrectly implyearlierworkdone. Hostwait includes properhostvisibility beforeconsumption. Destroy/reuse onlyaftercopyfinished; no globalcompute drain atreadout wait. Newlane onlyoptin when RGB_GRID_VJP_WORKER_DEVICE env nonempty; defaultnativequeue behavior unchanged. Candidate join drains allbranchwork beforeoptimizer/checkpoint/completion callback.

# Shared interfaces -- fixed for concurrent work
## Native VJP worker owns
Files src/backend/vulkan/kernels/Bilagrid.cpp and NEW src/backend/vulkan/kernels/BilagridBranch.h only. Expose:
namespace spirula {
void bilagrid_ppisp_rgb_vjp_v1(BilagridReader bilagrid, const float* rgb, const float* v_output, float* v_rgb, int N, int L, int H, int W, int h, int w, backend::Stream stream = backend::kDefaultStream, const int* grid_indices = nullptr);
}
Header includes existing BilagridBindings.h and BackendRuntime.h. Refactor sharednative v1 RGBdispatch, no duplicatekernel/Slangmath. Existing public v1full/grid-only behavior unchanged. Honor stream sameasoriginal. RGBalias allowed. No otherfiles owned.
## Transfer-lane worker owns
Files src/backend/vulkan/VulkanContext.h/.cpp, VulkanRuntime.cpp and NEW src/backend/vulkan/VulkanBranchReadout.h (directincluded internal Vulkan headers ONLY ifneeded; coordinate withparent). PublicAPI:
namespace backend::vk {
class BranchReadout {
 public:
  explicit BranchReadout(size_t capacity_bytes);
  ~BranchReadout();
  BranchReadout(const BranchReadout&) = delete;
  BranchReadout& operator=(const BranchReadout&) = delete;
  void submit(const void* device_source, size_t bytes, backend::Stream stream = backend::kDefaultStream);
  const void* wait();
  size_t size() const;
 private: struct Impl; std::unique_ptr<Impl> impl_;
};
}
Class persistentcapacity, submit invokedmainrecordingthread before inputoverwrite, ownsimmutableGPU snapshot andpinnedhostdestination. wait CPU-only completion+visibility; returnedpointer remainsvalid untilnextsubmit/destruction. BackgroundCPU thread may wait whilemain enqueuesunrelatedenginework; neverrecordsamestream concurrently. Multipleobjects sharecopylane submission mutex but waitmustnotblockanotherobject'ssubmit. Refuseoversize/overlappingreuse invalidcalls, no silentpageablefallback. Pinnedhostbackingmay be internallyrawVkBuffers. capacity allocations reused no perframebigallocation. No VulkanRuntimepublicbackendneutralAPI overhaul.
## Integration owner owns
Allotherrequired files: new app RGBGridVjpExecutor, Main.cpp workerdispatch, TrainerCore lifetime/ordinaryCLI install, EngineBilagrid forward/backward hook sites, EngineTrainStep preoptimizer barrier, EngineCheckpoint failureguard, anynewenginehookheader/source, g1_native_proof.cpp realoperatorfixture andnewsourceproof/faultentrypoints, cmakesourcefile ifneeded. You own whole end-to-end integration and requestedfixtures, not just planning. No edits in native/transferowner files. Read their headers/API above evenbeforefilesappear; messageparent ifinterfacechange needed.
Selector SS_RGB_GRID_VJP_WORKER_DEVICE=uuid:B, mustconflict witholdimage-strip/B1/B2. Workerinitialization may inheritselector solelytoenablecopyqueue, but mustnotrecursivelyspawnworker. Reuse existing process/sharedmemory/event patterns, not a new generalframework or duplicatedmath. Existingoldstripimplementationunchanged except genuinelysharedguardcutoverifrequired, coordinateinterface.
Startpreimage/currentgrid readout atforward beforepoolreuse; stagecurrentcameraq16/bounds andpreimage toB early. Atbackward snapshot incomingRGBcotangent beforeAoverwritesit; Bupload cotangent, zeroresult, runexisting grid-only v1. A RGB-only helper andcontinuesrestbackward. Return rawgridgrad tocorrect sparse batchslot. Scopeoneview/onepass, freshframe/step/camera/extent identities. Staleresults/nonfinite/workerlossrefuse. Pre-firstoptimizerjoin; safecheckpointfailuresemantics. Allnative regularizers andupdatesonceonA. No fakefallback/native retry on workererror. No defaultchange.

# Required evidence/fixtures to implement, not run midflight
Integration supplies runnable g1 modes with exact documentedcommands forparent. Suggested names rgb-grid-vjp-check --device uuid:A|B, rgb-grid-source-proof --resumeSOURCE --deviceA --worker-deviceB --outputNEW --input-index847, rgb-grid-source-failure-proof sameargs. Mayreuseexisting sourceproof capture routines but newmathseam proofmustnotpretendB renderspixels.
Operatorfixture: REALnativev1full vs grid-only+newRGB-only outputs, aliased incoming/outputgrad, irregularimageedges, q16selectednonzerocamera→compacted0 indexing+bounds, finitecontrols/refusals. Also actual BranchReadout immutable snapshot under sourceoverwrite, completion/hostvisibility/lifetime semantics with realGPUcommands, not mockecho. Focuspermanenttest on plausibleconsumerbugs, no source/wordingassertions.
Sourceproof: protectedsource10000, originalhorizon30000, actualoneupdate to10001; existingnative-repeat/gradient/appearance thresholds UNCHANGED, authorityfullRGB/lastIDexact native, relevantallrawgradientcomparisons. Bgridonly notoldtwo-roleRGBaudit. Allstatefinite. Sourceproofdiagnosticobserver mayrequireearlierjoin thanordinaryruntime; identifythat ratherthanclaimoverlapproof. Newmode should exercise REALworker/lane andrealengine, notfixture-onlyorstandalonefakeexecutor.
Workerlossfault: kill ONLY ownedworker beforefirstoptimizer barrier, attemptupdate/refusecheckpointpublication. Verify protectedsource untouched, nativecanonicalparams/moments/clocks notupdated; preservefaultoutputs/log. No fullrecoverycertificationclaim.
Parent budget: ONEfinaldevbuild, onefixtureeachGPU, onefreshsourceproof, onefreshsourcefaultattempt. No timedscreen/profile. Writers skip build/lint/test/formatters. Reportexactfiles+interfaces+unresolvedissues. If2failedattemptsameproblem, stopreport insteadoflooping. No nestedagents.

# Engineering
Read relevantREADMEsections. Commentswhyonly≤3lines, fixoverbudgetcomment touchedfunctions. No handeditgeneratedtrees/codegenAPI, noCUDAimpl, noPyTorchorPythondependency. Existing q_finite bulkhelper may be reused forsmallresultgradient validation; avoidfullimagehostfinite scans/new perframebigallocations. Existing docs updated byparent afteractualevidence; writers donoteditdocs toavoidsharedwrites.
