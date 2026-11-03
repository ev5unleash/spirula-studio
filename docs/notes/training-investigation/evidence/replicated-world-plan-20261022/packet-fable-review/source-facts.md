# Source facts for both experts

Read-only source audit, no build/run this planning turn. Paths relative to dedicated worktree. These facts refine the joint brief and take precedence over speculation.

## Existing engine-level API, not just raw kernel pointers

src/engine/EngineOptim.cpp:317-388,391-408,599-615 already has _fpbo_validate_seam, EngineFpboMode, FpboLaunchReset RAII, engine_fpbo_capture_data_gradients(step,cfg) and engine_fpbo_step_from_data_gradients(step,cfg). Capture allocates six fullCAPACITY FP32grad buffers in native PoolSlots; External validatesall6shapes. Seam requires initializedpacked3dgsforward, camera/intrinsics/radii, nativecodec optimizerstate even inCapture, perrowclocksifconfigured. External is NOT context-free optimizerAPI. WorkerreadonlyVALUEreplica cannot simplyinvoke this validationunchangedwithoutoptimizerbuffers; decide a clean capture-only admission/init seam that trulyallowsworkerWITHOUToptimizer, or explicitlyaccountandjustify anyreadonlyvalidationlayoutinstead. No duplicated/sharedworkeroptimizer update permitted. Do not allocateworkerfullmoments just to appeasevalidator withoutmakingtradeoffexplicit. TheexistingRAIIresetshouldbereused,notreimplemented.

## Existing G1 proofs and non-transfer

src/backend/tests/engine/g1_native_proof.cpp:
- :767-805 generic G1 numerical rejectsnonfinite and anycomponentexceeding atol+.003*max(abs(x),abs(y)); printedmaxabs/relRMSnotseparateacceptancebounds. Defaultatol0 actuallyselects BYTEequality (notfloatzero-tolerance).
- :370-385,1975-2009,8756-8767 Capture→restoreprestate→Internal→restore→loadsamecapturedsixfields→External→report_source requiresALLBYTESexact, including values/moments/codes/bounds/clocks/statistics/sharedcontext. Keep thisseam-specificroundtripcriterion. DoesNOT provespatialsumworldgradient equivalence.
- :1277-1318,8722-8750 oldsourcefixture uses view1188/1165/760, orderedraster, background/tiledebugdisabled, topologyandappearanceFROZEN, restoredstats; --fpbo3updates,owner6. Itdoesnotexerciseordinaryactiveappearance/topologyinput847.
- :7440-7520,8792-8824 perIMAGE6gradient/render/lossandordered equalIMAGEAVERAGE usesatol.0003+rtol.003; resultingreducedgradients mustgivebyteexactcanonicalstate. IndependentIMAGES notcomplementarysamecameraROWS, so this cannot silentlyauthorize spatialsum.
- :8878-8978 --fpbo-edges576rows/3blocks/64validtail,3updates initiallyemptythenunequaloverlap images. Bytezeroempty/invisiblegrads, carriedmomentum, clocksadvanceonce, exactInternal/Externalandreducedupdatestate. --fpbo-stop-check onlyinitialemptyupdate; disclaimsfullGate2numericacceptance.
- :8981-9100 --synthetic512rows,K15,3steps NON-FPBO; differenttolerances, notcapturequalification.
- :7568-7625 STOPchecks truncatedworkerrefusesnextpublication, stableIDs/artifact/poisonedownerreloadexact; NO globallymergedresumablecheckpoint claim.
- :6790-6822 Externalreplay exactrepeated/savedoutputs, producergradient equalityreportedbutnotrequired.
- :2999-3043,3602-3603,3625-3647,4798-4837 row-native-repeat/exactrender/exactzero applysharedscreenraster/appearance/loss, NOT independentlyprojectedworldgradients. PostupdateappearanceenforcesFINITEonly, notnativeparity.

Conclusion: Existing EXACTsamecapturedgradientInternal/Externalroundtrip issettledreuse. The spatial sixworldgradient/fullordinary-update equivalencecontract isUNDECLARED. Existing image-average/rastertolerances cannotbe repurposed. Plan must explicitlydealwiththis gap before anygatewhichneedsnewacceptance, without posthoctolerance or mislabelingscreenasequivalence. Conservative exact syntheticboundaries/roundtrip + immutableexistingendconsumeroneupdategates can establish screen-onlyevidence, notgeneralnumericalqualification. Ask/design choice if newworldthresholdwouldbematerial; do not leaveexecutorfreetoinventoneafterseeingresults.

## Minimal shared runtime proposal grounded in current source

- EngineState.cpp:12-25 processglobal engine singleton/nonowningpoolviews. ImageStripExecutor.cpp:630-699,1272-1276 persistentUUIDchild resetsengine+image_strip_worker; reuseoneprocess/device, notsecondengine thread.
- TrainerCore.cpp:1066-1123,1213-1218 authority restoresfullcheckpoint BEFOREexecutorconstruction; healthguard before checkpointstage/save :1231-1237,1304-1317. InitialworkerVALUESfromauthority ratherthansecondfullTrainerSession/checkpointoptimizerloader.
- Currentfork AFTERprojection/binning at EngineForward.cpp:396-400. Worker clearsworldandinstalls preparedscreen/intersectionviews ImageStripExecutor.cpp:1336-1355 thenpreparedscreenforward :1490-1493. Newworldsnapshot dispatch mustmove BEFORE nativeprojection e.g.EngineTrainStep.cpp:143-153; nativeworker independentlyprojects.
- Currentjoin merges screen+density+appearance ImageStripExecutor.cpp:1113-1158, calledBEFOREscreenVJPstash EngineLoss.cpp:294-301. Newworldcapture/reduce musthappen AFTERforward/backward screenstash and BEFOREoptim+density, e.g.EngineTrainStep.cpp:286-291; select External inplaceofInternal at nativeoptimizerentry ratherthanapplyExternalthenordinaryInternalagain.
- Existingcapture RAII resetsInternal, notpreviousnestedoverride EngineOptim.cpp:379-387,576-579; preserve/rejectnestingratherthanaccidentalleak. Capture skipclockincrement :466-475. ExistingvalidatorcouplesworkerCapture tooptimmoments; splitcaptureinputs fromupdatevalidation cleanly, preservingauthorityExternaladmission.
- Existingworker avoidsappearanceoptimizerinit EngineLoss.cpp:769-778. Loss/SSIM/optionallossmapcollectives are INTERLEAVED phases, notjustfinalsum ImageStripExecutor.cpp:334-346,1460-1489. Reusephasedcollectives includingactiveappearancegradients; currentFrame :119-150 hasNOT allnewworldsnapshotidentityfields.
- Distinctnew replicated-world mode in SAME executor/transport/ingestion/failuremachinery is conservative proposal. Do not growsecondTrainerSession/trainstep/mathimplementation; oldexperimentalstripmode remains available unlessmadeobsolete, native default unchanged. Poolownsdevicebuffer; hostmapping/pinnedlifetimes throughuploadfences mandatory :1140-1158.

Capture-only refactor must audit the full `_engine_fpbo_step` launch assembly and specialization/descriptor inputs, not merely relax `_fpbo_validate_seam`: worker moment pointers may be absent, quantization flags/value SH layout must still match, camera/radii/screen context remains real, and Capture must not increment clocks, write moments or run native optimizers. Existing `FpboLaunchReset` resets Internal; reject nesting or restore correctly rather than silently nesting. These are prospective implementation obligations, not already proven worker capability.
