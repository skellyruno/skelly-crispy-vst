# DSP consolidation milestone

Cinematic UI frozen. Original parameter IDs, ranges, plugin IDs and state format preserved. Digital antiderivative uses double precision and a preinitialized Hermite table; Analog cached rationalized antiderivative retains its transfer curve. Parameter and sample-rate guards added. No extra reported latency.

Local Linux verification: native VST3 and capture binary built; four DSP suites pass; 6/6 actual editor captures pass; preset round trip, planet binding, audio regression and 96-frame loop pass. Eight-instance serial 128-sample profile (512 blocks) at 48 and 192 kHz passed without deadline misses. Capture p95 3.98 ms on this run; not a DAW performance guarantee. Dynamics test verifies gain-computer knee continuity, ratio, recovery and relative bass protection in both modes at four rates. Digital numerical precision is improved; independent listening validation remains necessary. Earlier 192 kHz runs had deadline misses. No Windows or physical FL Studio claim.

Windows workflow updated in place to build exact main revision, standalone and VST3 and run all four DSP suites; no duplicate workflow. Quick4 upstream conversion warning remains.

Repository packaging: the approved 6,812,203-byte animation PNG is stored as eight binary parts to accommodate the Git connector upload limit. CMake reconstructs the original atlas in the build directory and requires SHA-256 `fcf250e9405628f56fd50328b68103b314c4b9267e8661064122064d700426f4`. Full-PNG authoring checkouts are supported with the same integrity gate. No change to the animation, DSP or plugin state.
