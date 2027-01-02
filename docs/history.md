# What was done, and when

A line for each record of [`deviations.md`](deviations.md), the newest first. A
record is written before its change: it says what CI will show, and its close says
what CI showed. "7 of 8" is how many of these predictions held. One that did not is
no fault left in the library: the record says what came of it.

`tools/trace/trace.py` makes the table from the records, and `8 · Records` holds it
to them (VERIFY-429). The first records, until October 2026, argue for goals that
WP leaves, and have no predictions.

What the pages said of coverage and proofs day by day, from April 2026 to January
2027, stood on two pages of notes until VERIFY-441. Git keeps them:
[`traceability-notes.md`](https://github.com/eclipse-canon-c/Canon-C/blob/7fd422f0a7f9afa59284b91e66753f979eee1b95/docs/traceability-notes.md) and
[`verification-notes.md`](https://github.com/eclipse-canon-c/Canon-C/blob/7fd422f0a7f9afa59284b91e66753f979eee1b95/docs/verification-notes.md)
as they were last. Each paragraph there speaks of its own day, and some were found
wrong since: what holds is in [`traceability.md`](traceability.md) and
[`verification.md`](verification.md).

<!-- trace.py: history -->

| record | day | what | predictions held |
|:--|:--|:--|--:|
| VERIFY-457 | 2027-01-02 | Three Functions of the Bitset Write Words as Words: Twelve Goals That Rested on an Argument Are Proved, and set_all Says That It Sets Each Bit | — |
| VERIFY-456 | 2027-01-02 | Twenty-Four Programs Check Their Annotations as They Run, on Every Push: a Pin Names the Contracts That E-ACSL Leaves Out | — |
| VERIFY-455 | 2027-01-02 | Which Bit a Search Finds and How Many Bits Are Set, Said by the Headers: Each Search Is Three Loops, and Coq Proves Fourteen Goals More | — |
| VERIFY-454 | 2027-01-02 | ColdFire Is Held to Its Pins | — |
| VERIFY-453 | 2027-01-02 | Nine Programs on Which E-ACSL Did Not End: a Truth Value in a Struct; and Which Contracts It Must Leave Out | 2 of 5 |
| VERIFY-452 | 2027-01-02 | Which Bit a Search Finds and How Many Are Set, Measured Again: a Loop for Each Step of a Search, and a Count as a Sum | 4 of 6 |
| VERIFY-451 | 2027-01-02 | The Loop That Fills a Vector Speaks of the Vector as It Came: the Cortex-M4's Sixteen Goals Are Proved | 4 of 5 |
| VERIFY-450 | 2027-01-02 | The PowerPC 405 Held to Its Pins, on a Model of QEMU That Has All Its Instructions; and ColdFire's C Library Built Without Its Code for Boards, and with C99's Formats | 4 of 5 |
| VERIFY-449 | 2027-01-02 | The Red Jobs of the Last Push: the Pins That parse_f32 Moves, the Order of Two Clauses Once More, a Harness, and a Proof That Is Found Late | 5 of 6 |
| VERIFY-448 | 2027-01-02 | The PowerPC 405 and ColdFire, With GCC and newlib Built for Them, Under QEMU: Measured First; the H8 and the HCS12 Named | 0 of 5 |
| VERIFY-447 | 2027-01-02 | SuperH, the ARM7TDMI, the PowerPC 440 and the 68020: the Older Embedded Families That Ubuntu's Own Packages Compile For | 4 of 6 |
| VERIFY-446 | 2027-01-02 | Which Bit a Search Finds, and How Many Are Set, in bits.h and in the Bitset; and the Loop That Fills a Vector of Structs Once More: Measured First | 4 of 7 |
| VERIFY-445 | 2027-01-02 | parse_f32: the One Width of util/parse.h That Cannot Be Made Safely of the Others; and How a Narrower Integer Is Read | 1 of 5 |
| VERIFY-444 | 2027-01-02 | What VERIFY-442 Measured Is Held: Fourteen Goals More in Coq on Every Push, and bitset_find_next Says What It Gives Past the End | 4 of 5 |
| VERIFY-443 | 2027-01-02 | The Two Red Jobs of the Last Push: an Order of Two Clauses That E-ACSL Needs, and a Closed Probe That Reads a Contract as It Was | 1 of 3 |
| VERIFY-442 | 2027-01-01 | Fourteen Goals More for Coq, Two Clauses That a Loop and an Early Return Keep, and a Loop That Fills a Vector of Structs: Measured First | 5 of 7 |
| VERIFY-441 | 2027-01-01 | The Two Pages of Old Notes Leave `docs/`: What Holds Is in One Place | 1 of 2 |
| VERIFY-440 | 2027-01-01 | A Block That an Allocation Gives Is Aligned, and a Rounded Size Is a Multiple: in the Contracts, With the Masks Proved in Coq on Every Push; and Seven False Claims That No Prover May Prove | 4 of 8 |
| VERIFY-439 | 2027-01-01 | The Red Jobs of the Last Push: Two Goals That Its Own Contract Closed, and a Distance That E-ACSL Takes for a Number Without Sign | 1 of 3 |
| VERIFY-438 | 2027-01-01 | That a Rounded Size Is a Multiple, and a Block Aligned: Contracts That Say So, and Their Masks in Coq, Measured First; and False Statements That No Prover May Prove | 7 of 10 |
| VERIFY-437 | 2027-01-01 | Held: What Is Proved at the Cortex-M4 and at Twelve Models More, and What a Second Checker Finds above `core/` | 3 of 7 |
| VERIFY-436 | 2027-01-01 | Nine Red Jobs of the Last Push: a Shell Line That Followed One Include, an Old Number, a Label That E-ACSL Misreads, and a Solver That Is Slow by Chance | 5 of 7 |
| VERIFY-435 | 2027-01-01 | What Twelve Functions Answer, in Their Headers; a Vector without a Buffer, Cut at 0; and What the Headers Said of Their Own Proofs | 2 of 7 |
| VERIFY-434 | 2027-01-01 | A Second Checker for `saturating.h`, `semantics/` and `data/`, and K-Induction Where Its Default Decides Nothing, All Measured First | 2 of 7 |
| VERIFY-433 | 2027-01-01 | What Is Proved at x86-64 Alone, Asked at Other Models Too: `algo/`, `util/` and the Macros' Functions at the Cortex-M4, and `saturating.h` at Twelve | 2 of 5 |
| VERIFY-432 | 2027-01-01 | What Twelve Functions Answer, in Contracts That WP Can Prove, Measured First; and a Pointer One Past the End | 4 of 6 |
| VERIFY-431 | 2027-01-01 | Nine Answers That No Contract States, Checked by CBMC | 2 of 3 |
| VERIFY-430 | 2027-01-01 | The Verification Page Says What Holds Today | 2 of 3 |
| VERIFY-429 | 2027-01-01 | What Checks Each Header, in a Table That a Script Makes; the History on a Page of Its Own; and the Other Pages Read Again | 2 of 3 |
| VERIFY-428 | 2027-01-01 | One Swap for Elements of Any Size, through 64 Bytes of Stack | 5 of 8 |
| VERIFY-427 | 2027-01-01 | No Element Comes before a Priority Queue's Front: Its Order, in Its Header, for Any Comparator | 5 of 8 |
| VERIFY-426 | 2027-01-01 | The Two Changes to Come, Measured Together: One Swap for Elements of Any Size, and the Priority Queue's Unit Whole | 5 of 6 |
| VERIFY-425 | 2027-01-01 | How Much Stack a Call Needs, Measured for Every Function; and That None Calls Itself | 3 of 3 |
| VERIFY-424 | 2027-01-01 | The Priority Queue's Order with the Swap That It Has Had All Along; and a Faster Swap for the Sorts and reverse, Measured before They Change | 8 of 8 |
| VERIFY-423 | 2026-12-31 | Three Red Jobs, for What Stood around a Proof; and What Two Proofs Still Need, Measured at the Cortex-M4 Too | 5 of 8 |
| VERIFY-422 | 2026-12-31 | Which Bits and, or and xor Leave: the Clauses in the Header | 4 of 6 |
| VERIFY-421 | 2026-12-31 | What VERIFY-412's Push Left Red: Fifteen Jobs, and One Condition That a Contract Did Not State | 2 of 5 |
| VERIFY-420 | 2026-12-31 | No Element Comes before the Front of a Priority Queue, of Any Size: the Order Stated and Kept by Each Call, Measured | 7 of 10 |
| VERIFY-419 | 2026-12-31 | Would the Tests Notice? The Question Kept, in a Script That Runs before a Release; and What It Found This Time | 4 of 5 |
| VERIFY-418 | 2026-12-31 | The Project's Security Page Shows What Nobody Has Explained Yet, and No More | 2 of 3 |
| VERIFY-417 | 2026-12-31 | Which Bits And, Or and Xor Leave: a Clause That Speaks of What Both Bitsets Held Before, and the Steps to It, Measured | 2 of 3 |
| VERIFY-416 | 2026-12-31 | What a Priority Queue Is For, on Every Small One: No Element Comes before the One in Front, Whatever the Order | 3 of 4 |
| VERIFY-415 | 2026-12-31 | What VERIFY-411's Push Left Red: a Script That Looked at the Last Eight Lines, Two Tests, and Other Words of E-ACSL's | 3 of 5 |
| VERIFY-414 | 2026-12-31 | Get Finds What Insert Stored: the Hash Map's Order in Its Header, and What Each Call Makes of It | 4 of 8 |
| VERIFY-413 | 2026-12-31 | What a Caller Can Rely On, in the Contracts of Eleven Headers, and Seventeen Callers That Use It Proved on Every Push | 1 of 6 |
| VERIFY-412 | 2026-12-31 | What a Hash Map Is For, on Every Small Map: the Sixteen Functions of `data/hashmap/` Under CBMC | 3 of 3 |
| VERIFY-411 | 2026-12-31 | What the New Tests Met in Sixteen Jobs: A Loop That a Compiler Gets Wrong, abort() Twice, and Seven Warnings | 3 of 7 |
| VERIFY-410 | 2026-12-31 | Does Get Find What Insert Stored? The Hash Map's Order, Stated and Proved in a Copy First | 5 of 6 |
| VERIFY-409 | 2026-12-31 | What a Program of v1.3.0 Has to Change, All of It: The Page Compared With the Headers, Name by Name | 2 of 2 |
| VERIFY-408 | 2026-12-31 | Would a Caller's Proof Find What It Needs? Eighteen Small Callers, and the Clauses That They Lack: Measured First | 3 of 6 |
| VERIFY-407 | 2026-12-31 | What a Refused Call Leaves, in the Contracts of Eight Headers, and Five Callers That Use It Proved on Every Push | 5 of 6 |
| VERIFY-406 | 2026-12-31 | The String Pool's Contracts in Its Header: Every Function of `util/` That WP Can Prove Is Proved | 5 of 6 |
| VERIFY-405 | 2026-12-31 | What a Call That Is Refused Leaves, Said So That a Caller's Proof Can Use It: Measured First | 4 of 5 |
| VERIFY-404 | 2026-12-31 | GCC's 64-Bit Remainder on MicroBlaze Is Wrong, and `checked_mod_i64` Does Without It; Two Lists Brought to What the Last Push Measured | 6 of 6 |
| VERIFY-403 | 2026-12-31 | Would the Tests Notice? One Small Wrong Change at a Time, Six Thousand Times; and the Tests That Were Missing | 1 of 5 |
| VERIFY-402 | 2026-12-31 | Thirty-Nine Condition Outcomes That Were Said to Be Out of Reach, Reached; and the One That No Test Had Asked of the Arena | 2 of 4 |
| VERIFY-401 | 2026-12-31 | The String Pool's Two Functions, Their Contracts Written and Measured on a Copy First | 5 of 6 |
| VERIFY-400 | 2026-12-31 | A Read-Only Byte View's Own Functions; Four Contracts That Say More; and the Last Four Conditions of `slice.h` | 7 of 9 |
| VERIFY-399 | 2026-12-31 | Checked Arithmetic at `i64`; and the Two Goals That `checked.h` Had Left Open Since VERIFY-002, Proved | 7 of 10 |
| VERIFY-398 | 2026-12-31 | `7`'s Gate Where No Goal Is Left, Two Pins of E-ACSL's, and What the Last Push Measured, Held | 5 of 6 |
| VERIFY-397 | 2026-12-30 | Checked Arithmetic at `i64` and a Read-Only View's Own Functions, Written and Measured on a Copy First | 4 of 5 |
| VERIFY-396 | 2026-12-30 | What the Comparisons Compare and the String Buffer's Appends Add, in Their Contracts | 6 of 7 |
| VERIFY-395 | 2026-12-30 | The String Buffer Without a C Library | 4 of 5 |
| VERIFY-394 | 2026-12-30 | The Proofs of `util/` and of the Sorts Held to What CI Gave; a Check That Some Calls Break, Taken Out; a Loop's Variant Proved; and What CPAchecker Answered | 7 of 9 |
| VERIFY-393 | 2026-12-30 | A Measured Program That Stops Fails No Job; and What Stopped Eva After `cstr_join`, Repaired and Asked Again | 2 of 5 |
| VERIFY-392 | 2026-12-30 | What the Library's Comparisons Compare and the String Buffer's Appends Add, Said in Their Contracts, Measured on a Copy First | 1 of 3 |
| VERIFY-391 | 2026-12-30 | A Program That Uses `util/` Under Eva and E-ACSL, and Its Harnesses Under CPAchecker, Both Measured First | 1 of 5 |
| VERIFY-390 | 2026-12-30 | Contracts for 77 of `util/`'s Functions, for Texts and Data of Any Length, Measured First; and `mem_move` Says What It Leaves | 6 of 7 |
| VERIFY-389 | 2026-12-30 | `util/` Under CBMC: Each of Its Ninety-Six Functions Against What Its Header Says | 3 of 4 |
| VERIFY-388 | 2026-12-30 | The Sorts' Contract: the Array in Order, with the Elements It Had; and the Lemmas of `algo/`'s Proofs, Which No Job Proved | 5 of 7 |
| VERIFY-387 | 2026-12-30 | The Three Containers That Grow in the Heap Under CBMC, the Headers' Examples Built and Run, a Loop's Variant Measured Where Its Function Claims to End, and the Last Push's Red Jobs | 7 of 8 |
| VERIFY-386 | 2026-12-30 | What VERIFY-385's Push Found Repaired, Its Five Proofs Pinned, and a Test for Each Contract's Message | 7 of 9 |
| VERIFY-385 | 2026-12-29 | What an Audit of the Library Found: Checks That Let a Wrong Use Pass, Text That Came Out Wrong, Memory Released Too Soon | 7 of 10 |
| VERIFY-384 | 2026-12-29 | A Stale Borrow That Passed: One ID for Each Lifetime Where They Are Tracked, and the Limit of the Other Builds Stated | 6 of 9 |
| VERIFY-383 | 2026-12-29 | algo/: What map and fold Make, under WP, and reverse Pinned | 5 of 5 |
| VERIFY-382 | 2026-12-29 | The Conditions That Nothing Measured: Cover TUs for the Macros, dynstring.h's Tests, and Pins for MC/DC | 7 of 7 |
| VERIFY-381 | 2026-12-29 | The Documents' Figures Held to the Pins, What Was Missing from Them, and reverse's Two Steps | 7 of 7 |
| VERIFY-380 | 2026-12-29 | What reverse Leaves in the Array, under WP, and filter's Last Step | 6 of 7 |
| VERIFY-379 | 2026-12-27 | What filter and unique Leave in the Array, under WP | 6 of 7 |
| VERIFY-378 | 2026-12-27 | More Time for pool.h's Slowest Harness in CPAchecker | 4 of 4 |
| VERIFY-377 | 2026-12-27 | The Pins VERIFY-376 Missed, and CPAchecker's Overflow Check Held on algo/'s Typed Functions | 4 of 5 |
| VERIFY-376 | 2026-12-27 | mem_copy and mem_swap Say What They Leave, Not Only Where | 6 of 8 |
| VERIFY-375 | 2026-12-27 | algo/'s Nine Families Held to Their Pins, and Its Typed Functions under CPAchecker | 5 of 6 |
| VERIFY-374 | 2026-12-26 | algo/'s Nine Modules Have a Driver Each, and Their Typed Functions Contracts and Coverage | 7 of 8 |
| VERIFY-373 | 2026-12-26 | A Test's Fixture Leaves the Stack, and algo/'s Overflow Check Is Held | 4 of 4 |
| VERIFY-372 | 2026-12-26 | Eva and CPAchecker Read algo/, and util/'s Tests Reach What Fails | 7 of 8 |
| VERIFY-371 | 2026-12-25 | algo/'s Proofs Are Held to Pins, Its Sizes and Statements Pinned Anew, and CPAchecker Measures It | 4 of 5 |
| VERIFY-370 | 2026-12-25 | algo/'s Functions Have Contracts, Measured, and CBMC Checks Their Results | 6 of 7 |
| VERIFY-369 | 2026-12-25 | The Vector's Views and the Priority Queue's Typed Functions Have Contracts, Proved, and CBMC Checks What WP Leaves | 9 of 9 |
| VERIFY-368 | 2026-12-25 | The Proofs at LEON3 and TriCore Are Held to Pins | 2 of 2 |
| VERIFY-367 | 2026-12-25 | The README Names EverParse and HACL*, and Says What parse.h Reads | 2 of 2 |
| VERIFY-366 | 2026-12-25 | Four More Machine Models Are Committed, and core/ Is Measured at LEON3 and TriCore | 3 of 4 |
| VERIFY-365 | 2026-12-25 | The Contracts of compare.h's Four Floating-Point Comparators State the Result Exactly | 7 of 7 |
| VERIFY-364 | 2026-12-25 | The dsPIC Stays Compiled and Not Run; the Cheatsheet Turns a Word's Bits Round and Writes a Varint | 4 of 4 |
| VERIFY-363 | 2026-12-25 | pool_init's Contract Says that a Call that Fails Leaves the Pool as It Was | 3 of 3 |
| VERIFY-362 | 2026-12-25 | The Contracts of compare.h's Twenty Integer Comparators State the Result Exactly | 8 of 8 |
| VERIFY-361 | 2026-12-25 | Why contract_test Stopped at MinGW's Release Build: GCC Describes a Function's Cold Part with Another Frame; the setjmp Switch Out, One Flag In | 6 of 6 |
| VERIFY-360 | 2026-12-25 | A Probe for Any Change of a Contract, and Its First Four Questions: pool_init's Untouched Pool, vec's Views, the Priority Queue's Typed Functions, the Comparators' Exact Results | 9 of 12 |
| VERIFY-359 | 2026-12-25 | Five More Machine Models for Frama-C, Generated and Read, Neither Committed nor Proved at Yet | 6 of 6 |
| VERIFY-358 | 2026-12-25 | dsPIC33 under Microchip's Own Simulator: Whether MPLAB X Installs, Runs and Carries the Tests in CI, Measured | 1 of 2 |
| VERIFY-357 | 2026-12-25 | The Proofs' Package Index No Longer Waits for a Mirror; the Proof Workflows' Stale Words; and Four More Left for Their Files' Next Change | 3 of 3 |
| VERIFY-356 | 2026-12-25 | hashmap_insert Gives a Key the Map Has Its New Value at the Load Limit Too | 10 of 10 |
| VERIFY-355 | 2026-12-25 | CodeQL's Second Build of the Library Held to Its Pins | 3 of 3 |
| VERIFY-354 | 2026-12-25 | hashmap_insert at the Load Limit: What Updating a Key the Map Has Does to Its Proof, Measured in a Copy First | 6 of 7 |
| VERIFY-353 | 2026-12-25 | CodeQL's Findings Argued and Held to Pins, and a Second Build of the Library | 4 of 5 |
| VERIFY-352 | 2026-12-25 | The Cheatsheet by Need: "What Do You Need?", Every Public Header in It, and Twenty-Seven New Cases | 3 of 3 |
| VERIFY-351 | 2026-12-25 | The Semantic Freeze Begins with v2.0.0, Not with v1.2.0 | 2 of 2 |
| VERIFY-350 | 2026-12-25 | CodeQL on the Library, the Workflows and the Scripts, Measured First | 7 of 7 |
| VERIFY-349 | 2026-12-24 | The Repair of `1 · Build & test`: Clang on Windows in a Job of Its Own, `clang-cl`, and MSVC's Jobs as They Were | 5 of 6 |
| VERIFY-348 | 2026-12-24 | '71 and a Part of '10: the Sanitizers at `-m32`, and Clang on Windows in the Jobs That Were Named for It | 1 of 5 |
| VERIFY-347 | 2026-12-24 | '64: the Idioms Catalogue Rebuilt, Its Self-Test Repaired, and Run by `8 · Records` on Every Push That Changes What It Reads | 3 of 3 |
| VERIFY-346 | 2026-12-24 | '98, the Repair of the Windows Jobs: the Programs Built for the C Library ThreadX Is Built For, and `outside_test.c`'s Interrupt the Tick's There Too, With a Thread That Gives Its Processor Up | 9 of 9 |
| VERIFY-345 | 2026-12-24 | '98, ThreadX on Windows: the Adapter on ThreadX's Windows Ports, at x64 and x86 and at x64 for Several Cores, Built by Visual C++ and Run in CI, With the Guide's Section on It | 7 of 10 |
| VERIFY-344 | 2026-12-24 | an `apt-get update` That Does Not Wait for an Index That Stops Coming: Two Minutes a Try, Three Tries, in the Install Action and in the Sixteen Steps of `1`, `2` and `3` That Install Ubuntu's Packages Themselves | 7 of 7 |
| VERIFY-343 | 2026-12-24 | '97, ThreadX on Several Cores: the Adapter on ThreadX's SMP Ports, Its Linux One and the Cortex-A9's on Four Cores Under QEMU; a Check That Fails Outside a Thread Takes ThreadX's Lock, Which Stops the Other Cores | 9 of 10 |
| VERIFY-342 | 2026-12-24 | `algo/`'s Typed Macros Check Their Pointers Under Visual C++'s `/analyze` Too, the Comparison in Two Pairs of Parentheses, and the Step of `3` That Measured It Goes | 8 of 8 |
| VERIFY-341 | 2026-12-24 | '96, ThreadX on Cortex-R: the Adapter's Test and the Guide's Examples on ThreadX's Cortex-R5 and Cortex-R52 Ports under QEMU, Each Without the FPU and With It, a Job a Core in `20 · ThreadX` | 9 of 9 |
| VERIFY-340 | 2026-12-24 | What `3` Found in VERIFY-339: the Typed Macros' Check Is Left Out Under Visual C++'s `/analyze`, Which Warned at Each Use, and an `X_decl.h` Tests Its `X.h` as an Include Guard Does, Which Cppcheck 2.19 Reads Right; Six Workflows | 9 of 9 |
| VERIFY-339 | 2026-12-24 | `algo/` Read Function by Function Against Its Comments: Elements of Any Size Sorted and Reversed, Filtering in Place, Typed Macros That Check the Type, Declarations That Go With Their Header; Six Workflows | 12 of 13 |
| VERIFY-338 | 2026-12-23 | Visual C++ as C++ Fails the Push: All Six Kinds of Job of `21 · C++` Enforced | 4 of 4 |
| VERIFY-337 | 2026-12-23 | What CI's Jobs May Do: Each Workflow States That Its Token Reads the Repository and No More, the Two Actions of Others Taken at a Commit, and `8 · Records` Holds Both; Seventeen Workflows | 7 of 8 |
| VERIFY-336 | 2026-12-23 | `21 · C++`'s First Run Read: What Visual C++ Found Repaired, Apple's Clang and MinGW Enforced; a Dynvec's `push`, `insert` and `extend` No Longer Reported Unused; the ThreadX Adapter's Test as C++17 | 6 of 7 |
| VERIFY-335 | 2026-12-23 | C++17 and Later: One Text of the Headers for Both Languages, a Type That Is Not Copied as Bytes Refused, the 63 Tests Compiled as C++ in a New Workflow, `21 · C++`, and No C++ Library, as the Author Chose; All Twenty-One Workflows | 13 of 13 |
| VERIFY-334 | 2026-12-23 | What VERIFY-332 Turned Up: the `misra` Job Told Its Platform, and the Library Read as a 64-Bit and as a 32-Bit One, Three 21.16 and One 10.8 Argued, as the Author Chose; and the Notice GitHub Dropped from `20`, Posted Again; Three Workflows | 5 of 5 |
| VERIFY-333 | 2026-12-23 | Two Tests' Own Code Mended: the End of `map_test.c`, Which MSVC Refuses in Release, and the Functions `fold_test.c` Gives by Name, Which GCC 4.9 Refuses; and Again What VERIFY-330 and VERIFY-331 Predicted of the Jobs That Did Not Run; Four Workflows | 9 of 9 |
| VERIFY-332 | 2026-12-23 | '92, ThreadX's Ninth Record: the Adapter Read by the Static Analyzers That Read the Library, MISRA C:2012's First, Against ThreadX's Own Headers on Each of Its Ports; and a Build That Turns ThreadX's Error Checking Off, Refused, as the Author Chose | 5 of 7 |
| VERIFY-331 | 2026-12-23 | What UndefinedBehaviorSanitizer Finds Ends the Test, Where It Was Printed and the Test Passed; a Canary That Holds It; and Two Fuzz Twins Whose Own Callbacks Overflowed; VERIFY-330's Push, and No Workflow More | 0 of 4 |
| VERIFY-330 | 2026-12-23 | `algo/`'s API Before v2.0.0: The Caller's Context at Map Too, and No Map Cut Short; an `Option` Where an Index May Be Missing; One Form of the Fold That Can Fail; Empty Arrays Taken at Every Level; Typed Macros That Leave the Function's Type to the Compiler; and the Headers for Separate Compilation, Built by a Test for the First Time; Five Workflows | 10 of 12 |
| VERIFY-329 | 2026-12-23 | `util/`'s API Before v2.0.0: One Text With Its Length, `str_t`, Taken and Given by Every Header; `cstr_` for the Functions on C Strings; Splits, Reads and Interning That Say Why They Failed; Numbers Read as People Write Them; Log Levels That Are Not `<syslog.h>`'s; and No `goto` Left in the Library; Five Workflows | 11 of 12 |
| VERIFY-328 | 2026-12-22 | `util/`'s Defects Fixed Before Its API Is Reviewed: Writes Not Stored That Said Ok, Streams Cut Short, a Seed That Was Not PCG32's, a Table Too Small for Its Capacity, a Clock That Jumps on Windows, and Others; Each With Its Test, Which Makes the C Library Fail Where It Must; Five Workflows | 12 of 12 |
| VERIFY-327 | 2026-12-22 | '92, ThreadX's Eighth Record: a Canon-C Check That Fails Outside a Thread, as the Author Chose, Calls the Application's Hook and Then Stops Everything; Tested on Every Port in Five Places, and on the Cortex-M4's Port Built to Mask Interrupts by Priority | 6 of 7 |
| VERIFY-326 | 2026-12-22 | '92, ThreadX's Seventh Record: the Adapter's Test and the Guide's Examples on ThreadX's RISC-V 32 and RISC-V 64 Ports under QEMU, Each Without an FPU and With One, a Job a Core in `20 · ThreadX` | 7 of 7 |
| VERIFY-325 | 2026-12-22 | '92, ThreadX's Sixth Record: the Adapter's Test and the Guide's Examples on ThreadX's Cortex-M0, M7, M33 and M55 Ports under QEMU, a Job a Core in `20 · ThreadX`, the M4's Kept | 7 of 7 |
| VERIFY-324 | 2026-12-22 | '92, ThreadX's Fifth Record: the Author's NUCLEO-F446RE: the Programs Linked for the Board, Run on QEMU's STM32F405 and Attached by `20 · ThreadX`, and Run on the Board by `tools/threadx/nucleo.py` | 7 of 7 |
| VERIFY-323 | 2026-12-22 | '92, ThreadX's Fourth Record: the Adapter's Test and the Guide's Examples Linked Against ThreadX's Cortex-M4 Port, Hard Float, and Run on QEMU's `mps2-an386` in `20 · ThreadX` | 6 of 7 |
| VERIFY-322 | 2026-12-21 | '92, ThreadX's Third Record: the Guide, `docs/threadx/README.md`, and Two Example Programs, Built and Run Against ThreadX in `20 · ThreadX`, Each Printing Its `.out`, and Compiled for the Cortex-M4F | 6 of 6 |
| VERIFY-321 | 2026-12-21 | '92, ThreadX's Second Record: the Adapter, `integrations/threadx/canon_threadx.h`, as the Author Chose (a Wrong Call a Failed Contract, a Wait That Ran Out `ERR_TIMEOUT`, the Failing Thread Suspended After the Integrator's Hook), Tested Against ThreadX's Linux Port at x86_64 and i386 and Compiled for the Cortex-M4F; Three Workflows Narrowed to `integrations/autosar/` | 7 of 7 |
| VERIFY-320 | 2026-12-21 | '92, ThreadX's First Record: the Kernel Pinned by Its Commit and a Manifest of Its Files, and Measured in CI Before Any Adapter Code, in a New Workflow `20 · ThreadX`; Its Linux Port Built and Run at x86_64 and i386, What 107 Calls Return, Its Cortex-M4 Port Built Soft and Hard Float | 7 of 7 |
| VERIFY-319 | 2026-12-21 | '91: CHEATSHEET.md's 29 Entries Left, Written From the Library as It Is, No Function or Macro Added; All 50 Constructs With an Entry, 117 SAFE Blocks Compiled in CI; "Not Yet" Answered and Removed; Two Workflows | 3 of 3 |
| VERIFY-318 | 2026-12-21 | '91: CHEATSHEET.md's SAFE Blocks Compiled in CI, Each in a Scaffold With the Headers Its Entry Names; Its Table Checked, the 29 Constructs Without an Entry Marked; Declarations' Eight Entries Written; Two Workflows | 3 of 3 |
| VERIFY-317 | 2026-12-21 | '93: CRCs in a Header of Their Own, `util/crc.h`: Thirteen Standard CRCs by Their Catalogue Names, AUTOSAR's Seven and Six of Zephyr's, Each a Function and Its `_update`, Computed Bit by Bit With No Table; Their Test, 126 Checks; the Tests Counted 63 in Every Pin and Document; Six Workflows | 13 of 13 |
| VERIFY-316 | 2026-12-20 | '93: `saturating.h` a Proof Unit, `frama-c-saturating`: Its WP Job, 963 of 963, Its Agreement and Smoke Pins From the Probe's Three Measures, Its Eva Program at the Ten Models and E-ACSL, MetAcsl's Core Part; the Probe Closed; Ten Workflows | 11 of 11 |
| VERIFY-315 | 2026-12-20 | '93: the MSP430's Large Model Builds `saturating_test` at Every Build Type, Its Pin Removed; Four Workflows | 6 of 6 |
| VERIFY-314 | 2026-12-20 | '93: `saturating_mul_usize` and `saturating_mul_isize` Computed Twice as Wide at Pointer Widths of 32 Bits and Fewer, the Author's Candidate; LEON3's Pin and the MSP430's at `-O0` Gone, RX's Naming GCC's Bug; the Probe Closed; Seventeen Workflows | 13 of 17 |
| VERIFY-313 | 2026-12-20 | '93: VERIFY-312's Probe, Its Second Version: the Code of the Functions Where the Test Fails, the Pieces of the Failing Computations Each Compiled Alone, and a Candidate Pointer-Width Product; Two Workflows | 8 of 9 |
| VERIFY-312 | 2026-12-20 | '93: `saturating_test`'s Failures at VERIFY-311's Run, Pinned at LEON3, RX and the MSP430's Large Model; `xtensa`'s `__divdi3` Fixed; `saturating.h`'s Comment on Its Divisions Corrected; a Probe of What Fails at RX and the MSP430, Measured First; Seventeen Workflows | 16 of 18 |
| VERIFY-311 | 2026-12-20 | '93: Saturating Arithmetic in a Header of Its Own, `core/primitives/saturating.h`: Thirty Functions With Contracts, Their Test and CBMC Harnesses, and WP's Proof Measured by a Probe, Report Only; the Tests Counted 62 in Every Pin and Document; Seventeen Workflows | 13 of 18 |
| VERIFY-310 | 2026-12-19 | '15: TriCore's Pin: VERIFY-309's Outcome at TriCore 1.6.1 and 1.6.2 Held, `tricore.py check` in 8 · Records; Three Workflows | 8 of 8 |
| VERIFY-309 | 2026-12-19 | '15: Files for the TriCore Tests Through QEMU's GDB Stub, `rename` POSIX's, the Build Script's Multilibs Told as They Are; the Toolchain Rebuilt, the Probes, the Controls and the Tests Measured, Report Only; Two Workflows | 7 of 7 |
| VERIFY-308 | 2026-12-19 | '15: TriCore 1.6.1 and 1.6.2, the AURIX TC2x's and TC3x's Cores, With the Community's GCC Built From Its Sources, on Ubuntu's QEMU Through Its GDB Stub: a Probe, Two Controls and the Tests, Measured, Report Only; Two Workflows | 6 of 7 |
| VERIFY-307 | 2026-12-19 | '81: ARC's Pins: VERIFY-306's Outcomes at the ARCv2 EM and HS Held, `arc.py check` in 8 · Records; Three Workflows | 8 of 8 |
| VERIFY-306 | 2026-12-19 | '81: A Test's End on Synopsys's QEMU for ARC by nSIM's Exit System Call, a Halt Counted as One; the Probe, Two Controls and the Tests at the EM and the HS, Measured, Report Only; Two Workflows | 6 of 7 |
| VERIFY-305 | 2026-12-19 | '81: ARC's ARCv2 EM and HS on Synopsys's QEMU for ARC, Built From Its Source: a Probe and the Tests, Measured, Report Only; Three Workflows | 5 of 8 |
| VERIFY-304 | 2026-12-18 | '80: The Tests Run on ARM9 and ARM11, the ARM926EJ-S (Armv5TEJ) and the ARM1136JF-S (Armv6), Under qemu-user, With Ubuntu's armel GCC and glibc; Three Workflows | 6 of 7 |
| VERIFY-303 | 2026-12-18 | '79: The Tests Run on Armv8-M, Cortex-M33 and Cortex-M55, Under QEMU's mps2-an505 and mps3-an547, in Their Secure State; Held to the Cortex-M Pins From Their First Run; Four Workflows | 7 of 7 |
| VERIFY-302 | 2026-12-18 | '29: CheriABI Taken On: ptr_align_up and ptr_align_down Keep the Capability, Three Tests Taught CheriABI's Sizes, and the Run in CheriBSD Enforced; Eighteen Workflows | 10 of 11 |
| VERIFY-301 | 2026-12-18 | '29: cheri-run Mended From Its Run 1: CHERI Clang Run as Root in the Container, and CheriBSD Booted With the QEMU Command cheribuild Prints; Run 2 Reported Only; Two Workflows | 9 of 9 |
| VERIFY-300 | 2026-12-18 | '29: Canon-C's Tests Linked for CheriABI and Run in CheriBSD Under QEMU-CHERI, in Cambridge's CHERI SDK Image; Run 1 Reported Only; Two Workflows | 4 of 9 |
| VERIFY-299 | 2026-12-18 | '29: The Four Subtractions of Addresses That CHERI Clang Refuses Where It Generates Code, Made on usize; the CHERI-RISC-V Compile Held; Eighteen Workflows | 10 of 10 |
| VERIFY-298 | 2026-12-18 | '29: CHERI's Nine Lines, mem_get_alignment and ptr_test.c's Masks Computed on usize; the CHERI-RISC-V Compile Enforced, Its Probe Pinned; Eighteen Workflows | 7 of 10 |
| VERIFY-297 | 2026-12-17 | '29: CHERI-RISC-V's Pure-Capability ABI, the Headers and Tests Compiled For with CHERI Clang in Cambridge's CHERI SDK Image; Run 1 Reported Only; Two Workflows | 9 of 9 |
| VERIFY-296 | 2026-12-17 | '56: Hexagon's 61 Tests Enforced at the Four Legs, as VERIFY-295's Run Passed Them; Two Workflows | 6 of 6 |
| VERIFY-295 | 2026-12-17 | '56: Hexagon's Legs Given liburing, the One Library Its qemu-hexagon Lacked; the Tests Built and Run under It, Reported Only; Two Workflows | 6 of 8 |
| VERIFY-294 | 2026-12-17 | '56: Hexagon's Legs Given the C++ Runtime the Toolchain's Clang Needs, Ubuntu 24.04's libc++ 18; the Tests Built and Run under Its qemu-hexagon, Reported Only; Two Workflows | 3 of 8 |
| VERIFY-293 | 2026-12-17 | '56: Qualcomm Hexagon, the Tests Built with Qualcomm's Clang 23.1.6 and Run under Its qemu-hexagon, Linux and musl, Fetched from CodeLinaro, Run 1 Measuring | 3 of 8 |
| VERIFY-292 | 2026-12-17 | '61: the C29x Held to Its Run 1: the Probe Pinned, lifetime_test.c's Debug Ids, Whose 8-Byte Atomic c29clang Rejects, Pinned, and the Check Enforced; the Docs' Types Corrected; Two Workflows | 4 of 4 |
| VERIFY-291 | 2026-12-17 | '61: TI's C29x, the Headers and Tests Compiled for It with TI's c29clang 2.2.2.LTS, Fetched from TI, at Its Three FPU Settings, Run 1 Measuring | 5 of 7 |
| VERIFY-290 | 2026-12-17 | '55: the C6000 Held to Its Run 2: the Probe Pinned and the Check Enforced; Two Workflows | 4 of 4 |
| VERIFY-289 | 2026-12-17 | '55: the Four Tests TI's cl6x Rejects, Fixed in Their Code, and the Probe's Reading of the Macros and the Listing; Run 2 Reported Only; Four Workflows | 8 of 8 |
| VERIFY-288 | 2026-12-17 | '55: TI's C6000 DSPs, the Headers and Tests Compiled for Them with TI's Compiler, cl6x 8.5.0.LTS, Fetched from TI, Run 1 Measuring | 7 of 7 |
| VERIFY-287 | 2026-12-17 | 15b: the e200 Held to Its Runs: the Probe Pinned, NXP's Compiler's Failure on random_test.c at -O2 in VLE Pinned, and the Check Enforced; Two Workflows | 4 of 5 |
| VERIFY-286 | 2026-12-17 | diag.h's Tokens, 2128, Pinned: VERIFY-285's Initializer, 20 More, Left 2 · Platforms Red; Two Workflows | 6 of 6 |
| VERIFY-285 | 2026-12-16 | 15b: diag.h's and borrow_test.c's Initializers Name a Member Where They Wrote {0}, and Three Tests Pass Pointer Variables, Where GCC 4.9 Warned; Fourteen Workflows | 10 of 11 |
| VERIFY-284 | 2026-12-16 | 15b: checked.h's Overflow Builtins from GCC 5 and diag.h's Pragma from GCC 7, So That NXP's GCC 4.9.4 Takes Their Portable C; the Compile Check Prints Every Error; Every Workflow but 12 | 12 of 13 |
| VERIFY-283 | 2026-12-16 | 15b: PowerPC e200 with VLE, NXP's GCC 4.9.4 Built from NXP's Sources and Patches, the Headers and Tests Compiled for It, Run 1 Measuring | 6 of 8 |
| VERIFY-282 | 2026-12-16 | '31: LoongArch64 Linux, the Tests under qemu-user with Ubuntu's Cross GCC 13.3 and glibc 2.39 | 5 of 5 |
| VERIFY-281 | 2026-12-16 | '32: arm64_32 Held to Run 1, Its Probe Pinned and Its Compile Check Enforced | 6 of 6 |
| VERIFY-280 | 2026-12-16 | '32: arm64_32, watchOS's AArch64 with 32-bit Pointers, Compiled for with Xcode 26.6's Clang and watchOS SDK, Run 1 Measuring | 5 of 6 |
| VERIFY-279 | 2026-12-16 | '60: TI C55x and MIL-STD-1750A Named under "Not Supported", Their Bytes 16 Bits | 2 of 2 |
| VERIFY-278 | 2026-12-16 | '51: VERIFY-039 Closed, the Paper's Corrections Listed by Section | 1 of 2 |
| VERIFY-277 | 2026-12-16 | '59's End: the RISC-V Tests With Gaisler's NCC for NOEL-V Held to Their Pins, a Step for Each Core | 8 of 8 |
| VERIFY-276 | 2026-12-16 | '59's Last Part: the RISC-V Tests With Gaisler's NCC for NOEL-V on QEMU's `virt` Machine, Report Only; and Why BCC2's Programs Start With the FPU Off, Corrected | 6 of 8 |
| VERIFY-275 | 2026-12-15 | '59: the LEON3 Tests in Gaisler's Own Board Support Package Held to Their Pins, and What BCC2's Code Does After Reading `%asr17` | 6 of 6 |
| VERIFY-274 | 2026-12-15 | '59: the LEON3 Tests in Gaisler's Own Board Support Package, the FPU Turned On in BCC2's Start-Up Hook, Report Only | 8 of 8 |
| VERIFY-273 | 2026-12-15 | '59: What Ends a Program in Gaisler's Own Board Support Package on QEMU's LEON3, Where VERIFY-272's Probe Printed Nothing: Six Programs Built With BCC2 and QEMU's Log of Their Traps, Report Only | 9 of 10 |
| VERIFY-272 | 2026-12-15 | '59's Third Part: the LEON3 Tests in Gaisler's Own Board Support Package, BCC2's Start Files, Trap Table, System Calls, Console and `_exit`, Report Only | 5 of 8 |
| VERIFY-271 | 2026-12-15 | '59's Second Part: the LEON3 Tests With Gaisler's BCC2 Held to Their Pins, a Toolchain Column in `tools/leon/pins.txt`, Gaisler's Archives' SHA-256 Pinned, and `option_test`'s Pin Measured With `-fno-ipa-sra` | 8 of 8 |
| VERIFY-270 | 2026-12-15 | '59's First Part: Gaisler's Own Toolchains, BCC2 for LEON and NCC for NOEL-V, Fetched From Gaisler and Probed, and the LEON3 Tests With BCC2, Report Only | 5 of 6 |
| VERIFY-269 | 2026-12-15 | '57: MicroBlaze, Xilinx's Soft Core, the Tests at Both Byte Orders on QEMU's MicroBlaze Configured as GCC's Smallest, With GCC and glibc Built From Ubuntu's Source Packages | 4 of 4 |
| VERIFY-268 | 2026-12-15 | '58's Second Part: the e5500, the RAD5545's Core, the Tests Run on QEMU's Model of It With GCC and glibc Built for It From Ubuntu's Source Packages | 4 of 4 |
| VERIFY-267 | 2026-12-15 | '58's First Part: the PowerPC 750, the RAD750's Core, Pinned for the 32-bit PowerPC Tests; the RAD5545's e5500 Measured, and Held Back by Ubuntu's C Library | 4 of 4 |
| VERIFY-266 | 2026-12-15 | '17's Last Part: WebAssembly, wasm32-wasi With Ubuntu's clang and wasi-libc, the Tests Run Under Node.js's WASI | 4 of 5 |
| VERIFY-265 | 2026-12-15 | '17's Second Part: Windows on Arm64, MSVC's ARM64 Compiler on GitHub's Windows Arm Runner | 5 of 5 |
| VERIFY-264 | 2026-12-15 | '17's First Part: 64-bit PowerPC Linux, Big-Endian With ELF V1 and Little-Endian With ELF V2, Under qemu-user | 3 of 4 |
| VERIFY-263 | 2026-12-15 | '25: TinyCC in CI, the Tests Built and Run by a C99 Compiler Without GNU C | 4 of 5 |
| VERIFY-262 | 2026-12-14 | '87's Last Part: The Nine Functions Left in data/ and semantics/ Whose Goals WP Leaves Unproved, Under CBMC | 4 of 5 |
| VERIFY-261 | 2026-12-14 | '87's Third Part: The Bitset's Twelve Functions Whose Goals WP Leaves Unproved, Under CBMC | 5 of 5 |
| VERIFY-260 | 2026-12-14 | '87's Second Part: Option's and Result's Combinators, Each Goal a Call Through a Callback, Under CBMC; Each Goal Given to Its Function by the Longest Name | 5 of 5 |
| VERIFY-259 | 2026-12-14 | '87's First Part: The Vector's Six Functions Whose Goals WP Leaves Unproved, Under CBMC | 5 of 5 |
| VERIFY-258 | 2026-12-14 | Frama-C in Canon-C's CI, Its Fourth Part: The Dispositions That No Longer Held | 2 of 2 |
| VERIFY-257 | 2026-12-14 | Frama-C in Canon-C's CI, Its Third Part: The Plugins CI Does Not Run, and Whether They Would Check What the Others Leave Out | 2 of 2 |
| VERIFY-256 | 2026-12-14 | Frama-C in Canon-C's CI, Its Second Part: What Each Plugin CI Runs Leaves Out, and Why | 2 of 2 |
| VERIFY-255 | 2026-12-14 | Frama-C in Canon-C's CI, Its First Part: the Plugins CI Runs, on What and Where, and the Release It Pins, 29.0, Against the Current, 33.0 | 2 of 2 |
| VERIFY-254 | 2026-12-14 | CPAchecker's Development Version Probed: Three Reproducers of 4.3's Defects, Under 4.3 and Under the Development Version's Image, and the Paths on GCC's Atomics Under the Latter, in a Workflow Run by Hand | 9 of 9 |
| VERIFY-253 | 2026-12-14 | CBMC and CPAchecker Side by Side: What Each Checks, on Which Inputs, and Each Run, Unit by Unit and Path by Path, With Why CPAchecker Leaves Out or Sets Aside What It Does | 3 of 3 |
| VERIFY-252 | 2026-12-13 | MetAcsl's Rule-Breakers and Its Unaccounted Goals Enforced | 3 of 3 |
| VERIFY-251 | 2026-12-13 | MetAcsl's Checks Counted Where Their Text Names Nothing: a Rule a Run, a Nameless Check WP Did Not Prove Counted as the Run's Rule's, and the Goals WP Did Not Prove Compared with the Checks Counted | 6 of 6 |
| VERIFY-250 | 2026-12-13 | MetAcsl's Rule-Breakers: Two Programs That Break the Library's Rules on Purpose, Run as a Fourth Part of `15 · MetAcsl`, Reported in This Run; docs/power-of-ten.md Revised | 3 of 6 |
| VERIFY-249 | 2026-12-13 | NASA's Power of Ten Assessed Rule by Rule: docs/power-of-ten.md and the README's Badge; Each Function's Statements Enforced | 4 of 4 |
| VERIFY-248 | 2026-12-13 | NASA's Power of Ten, Rule 4 Measured First: Each Function's Statements, as Frama-C's Metrics Counts Them, Pinned Beside Its Complexity and Reported, Not Failed, in This Run | 6 of 6 |
| VERIFY-247 | 2026-12-13 | CPAchecker Holds What Answered: region.h's Claims, slice.h and memory.h Under Predicate Analysis, and Their Overflow Checks; the Four Linux Machine Models Regenerated for Ubuntu's New Cross-Compilers | 9 of 9 |
| VERIFY-246 | 2026-12-13 | memops.h Says What a Caller Gives Its Five, How They Are Verified and Why Not __builtin_memcpy; the README's Foundations Name It, bits.h and compare.h; CPAchecker Again on #17's Input | 9 of 12 |
| VERIFY-245 | 2026-12-12 | CPAchecker in a Job per Path where Runs Reach 900 s; Predicate Analysis Told to Handle memcpy; region.h's Signed-Overflow Check Held; Every Path's Controls First | 9 of 9 |
| VERIFY-244 | 2026-12-12 | CPAchecker Holds ownership.h and arena.h's and pool.h's Debug Paths without Atomics; region.c's Hook Chosen by Ifs; slice.h and memory.h under Predicate Analysis Too | 8 of 11 |
| VERIFY-243 | 2026-12-12 | CPAchecker Holds arena.h's and pool.h's Release Paths; memory.h's and ownership.c's Sources Made Readable; Debug Paths without Atomics; an Exception's Frames and a Control's Warnings Shown | 10 of 12 |
| VERIFY-242 | 2026-12-12 | CPAchecker on the Allocators: memory.h, arena.h, pool.h, region.h, slice.h and ownership.h, Both Checks, Measured on CBMC's Paths within a Budget | 6 of 8 |
| VERIFY-241 | 2026-12-12 | CPAchecker Holds ptr.h, contract.h and lifetime.h's Plain Path: Three Overflow Runs and lifetime.h's Control Left Out, c11 and gnu Still Measured | 8 of 8 |
| VERIFY-240 | 2026-12-11 | CPAchecker on ptr.h, contract.h and lifetime.h, core/primitives/' Three Other Headers CBMC Checks: Their Harnesses, Controls and Signed Overflow, Measured on CBMC's Paths | 6 of 7 |
| VERIFY-239 | 2026-12-11 | CPAchecker's Signed-Overflow Analysis Held: Each Harness TRUE, the Control FALSE at Its Line | 5 of 5 |
| VERIFY-238 | 2026-12-11 | CPAchecker's Signed-Overflow Analysis on core/primitives/' Harnesses, Measured on Every Path, beside a Control That Overflows | 6 of 6 |
| VERIFY-237 | 2026-12-11 | CPAchecker's Controls and Set-Aside Harnesses Held FALSE at Their Claims; What Was Read from a Cut Line, Corrected | 4 of 5 |
| VERIFY-236 | 2026-12-11 | CPAchecker's Builtins Paths Held, Seven Set Aside and Four Undecided; Where Each FALSE Falls, and checked.h's Control Rewritten | 8 of 8 |
| VERIFY-235 | 2026-12-11 | CPAchecker on GCC's Builtins: bits.h's and checked.h's Harnesses on Their Builtins Paths, Measured | 5 of 5 |
| VERIFY-234 | 2026-12-11 | CPAchecker Holds compare.h's Twenty-Four Comparators; popcount Gets 1800 s of CPU of Its Own | 7 of 7 |
| VERIFY-233 | 2026-12-11 | CPAchecker on compare.h: Its Twenty-Four Comparators, Floats and NaN Among Them, Measured in a Third Job | 5 of 5 |
| VERIFY-232 | 2026-12-11 | CPAchecker Holds checked.h: Twenty-Seven Harnesses TRUE and the Control FALSE, the Three Multiplications Undecided Left Out as CBMC's Are | 6 of 6 |
| VERIFY-231 | 2026-12-11 | CPAchecker: popcount Held TRUE, All Eighteen of bits.h's Harnesses Held; checked.h's Thirty on the Proved Fallback Measured, in a Job of Their Own; Each Run's CPU Time Reported | 7 of 7 |
| VERIFY-230 | 2026-12-11 | CPAchecker Held: Its Archive's SHA-256 Pinned and Cached, SV-COMP's 900 s of CPU, Seventeen of bits.h's Harnesses TRUE and the Control FALSE, popcount Measured Again | 7 of 7 |
| VERIFY-229 | 2026-12-11 | '82, CPAchecker's First Part: bits.h's Harnesses Under a Second Model Checker, CPAchecker 4.3 from Its Zenodo Record, in a New Workflow `19 · CPAchecker`; Run 1 Measuring | 4 of 5 |
| VERIFY-228 | 2026-12-11 | core/ownership.h's Eight Functions Under CBMC | 5 of 5 |
| VERIFY-227 | 2026-12-11 | core/slice.h's Thirty-Six Functions Under CBMC | 5 of 5 |
| VERIFY-226 | 2026-12-10 | mem_equal_bytes Finds Two Empty Views Equal Wherever They Point | 8 of 9 |
| VERIFY-225 | 2026-12-10 | bytes_equal and str_equal Find Two Empty Views Equal Wherever They Point | 9 of 9 |
| VERIFY-224 | 2026-12-10 | MinGW's setjmp Switch Back In, for contract_test at -O2 Under mingw-w64 r777 | 5 of 5 |
| VERIFY-223 | 2026-12-10 | MinGW's setjmp Since mingw-w64 r777: VERIFY-152's Workaround Taken Out, the Three Tests That longjmp Built Without __USE_MINGW_SETJMP_NON_SEH | 4 of 5 |
| VERIFY-222 | 2026-12-10 | '42, CBMC's Ninth Part: core/region.h's Twelve Functions for Any Region Its Invariant Allows, on Five Paths, region_end Calling Its Hooks Last First and Resetting the Arena Attached When It Was Called, Each Run-Time Check Failing Exactly Where Its Precondition Is Broken | 5 of 5 |
| VERIFY-221 | 2026-12-10 | '42, CBMC's Eighth Part: core/pool.h's Twenty-One Functions for Any Pool of Up to 32 Slots of Up to 512 Bytes, Release and Debug, pool_init Reserving Exactly When Its Slots Fit, Each Run-Time Check Failing Exactly Where Its Precondition Is Broken | 5 of 5 |
| VERIFY-220 | 2026-12-10 | '42, CBMC's Seventh Part: core/arena.h's Twenty-Three Functions for Any Arena Its Invariant Allows, Release and Debug, Each Allocation Fitting Exactly When Its Block Does, Each Run-Time Check Failing Exactly Where Its Precondition Is Broken | 5 of 5 |
| VERIFY-219 | 2026-12-09 | '42, CBMC's Sixth Part: core/memory.h's Twenty-Seven Functions Against What memory.h Says Each Does, on Ranges of Up to 16 Bytes, and Each Run-Time Check Failing Exactly Where Its Precondition Is Broken | 5 of 5 |
| VERIFY-218 | 2026-12-09 | '42, CBMC's Fifth Part: contract.h's Three Functions as Built, Hosted and Freestanding, and lifetime.h's Ids at Three Atomic Levels for Every Value of the Counter; MSVC's x86 Loop Named as Absent | 6 of 6 |
| VERIFY-217 | 2026-12-09 | '42, CBMC's Fourth Part: ptr.h's Twenty-One Functions for Every Input Their Requires Allow, Their Pointers Into an Object of Any Size Below 2^56 Bytes, and One False Report of CBMC's Set Aside Strictly | 5 of 5 |
| VERIFY-216 | 2026-12-09 | '42, CBMC's Third Part: compare.h's Twenty-Four Comparators for Every Pair of Values, Each Result Against the Order It Promises, the Floats' NaN by CBMC's Own Test | 5 of 5 |
| VERIFY-215 | 2026-12-09 | '42, CBMC's Second Part: checked.h's Thirty Functions for Every Input, Each Result Against the Exact One and Each Refusal Against C's Undefined Cases, Four Wide Multiplications Solved With Z3, Four Runs Undecided | 6 of 6 |
| VERIFY-214 | 2026-12-09 | '42, CBMC's First Part: bits.h's Eighteen Functions Checked for Every Input, Each Against Its Full Specification, on GCC's Builtins and the Proved Fallback, in a New Workflow `18 · CBMC` | 5 of 5 |
| VERIFY-213 | 2026-12-09 | The Tests on AVR, an ATmega1284P, Under simavr, With Ubuntu 26.04's avr-gcc at -mdouble=64, in a New Job `avr` on `ubuntu-26.04` ('16) | 6 of 6 |
| VERIFY-212 | 2026-12-08 | '18, Phase B: the Sixteen Units of semantics/ and data/ Held at Cortex-M4 to What #18 and #19 Gave Alike, the One Goal x86_64 Proves Argued | 6 of 6 |
| VERIFY-211 | 2026-12-08 | The Tests on Bare-Metal RISC-V, 32-Bit and 64-Bit, Under QEMU, in a New Job `riscv` ('16) | 5 of 5 |
| VERIFY-210 | 2026-12-08 | The Tests on ESP8266's Xtensa Core, the LX106, Under QEMU, in a New Job `xtensa` ('11) | 5 of 5 |
| VERIFY-209 | 2026-12-08 | The Tests on MIPS, PIC32MX's M4K and Mongoose-V's R3000, Under QEMU, in a New Job `mips` ('11) | 6 of 6 |
| VERIFY-208 | 2026-12-08 | The Tests on ERC32, SPARC V7, Under GDB's Simulator, in `leon` ('11) | 6 of 6 |
| VERIFY-207 | 2026-12-08 | The Tests on SPARC LEON3 Under QEMU, With GCC and Newlib Built From Ubuntu's Sources ('11) | 5 of 5 |
| VERIFY-206 | 2026-12-08 | The Tests on Cortex-M7 Under QEMU, in `cortex-m`, Held From Their First Run ('11) | 6 of 6 |
| VERIFY-205 | 2026-12-07 | Armv8-M Compiled: Cortex-M33 and Cortex-M55, With Newlib and Picolibc ('26) | 5 of 5 |
| VERIFY-204 | 2026-12-07 | CompCert on the Cortex-R52 Held to Its Pin ('28) | 4 of 4 |
| VERIFY-203 | 2026-12-07 | CompCert on the Cortex-R52, Armv8-R's 32-bit State: Its Armv7-R Code, Run 1 Measuring ('28) | 5 of 5 |
| VERIFY-202 | 2026-12-07 | armhf's Tests Built for Armv8-A's 32-bit State, Under qemu-user's max CPU ('28) | 5 of 5 |
| VERIFY-201 | 2026-12-07 | bitset_mask_of's Shift Count Computed in 64 Bits (the Probe's W), and the Cortex-M4 Gap Probe Closed | 5 of 7 |
| VERIFY-200 | 2026-12-07 | The Cortex-M4 Gap Probe, Run 2: the Mask's Count in 64 Bits, and the Range's New Item Stated After the Store | 6 of 8 |
| VERIFY-199 | 2026-12-07 | The Two Goals Cortex-M4 Leaves: Read at Both Models, and Repairs Tried in Copies, Each Prover Alone | 5 of 10 |
| VERIFY-198 | 2026-12-06 | '18's Second Part, Phase A: the Sixteen Units of semantics/ and data/ Proved at Cortex-M4, Report-Only, Beside Their x86_64 Pins | 6 of 8 |
| VERIFY-197 | 2026-12-06 | '18, Phase C: MSP430X's 16-bit Model Committed and Drift-Checked, the Units Below Tier 1 Gated on Its Pins, Weekly and When They Change | 6 of 6 |
| VERIFY-196 | 2026-12-06 | frama-c-diag Pinned at 3077 / 3077, and an armhf-native Leg on a Processor Without a 32-bit State Ends Green With a Notice | 5 of 5 |
| VERIFY-195 | 2026-12-06 | diag_print Reads the Depth Once: Its Loop Proved Where size_t Is unsigned int, as at MSP430X's 16-bit Model | 5 of 9 |
| VERIFY-194 | 2026-12-06 | The Six Other Units Below Tier 1 Proved at MSP430X's 16-bit Model, Report-Only ('18, Phase B): error.h, option.h's and result.h's Drivers, borrow.h, diag.h, the Hashmap's Driver | 8 of 9 |
| VERIFY-193 | 2026-12-06 | Vendors' Compilers for the Architectures Already Tested, Named in docs/architectures.md: IAR, Arm Compiler for Embedded 6, Green Hills, TI's tiarmclang, Renesas' CC-RX, CC-RH and CC-RL, Synopsys MetaWare | 2 of 2 |
| VERIFY-192 | 2026-12-06 | core/'s Units Below Tier 1 Proved at MSP430X's 16-bit Model, Report-Only ('18, Phase B) | 7 of 8 |
| VERIFY-191 | 2026-12-06 | A 16-bit Machine Model: MSP430X's Small Memory Model, Generated from TI's GCC and Read in `10 · Machine models` | 9 of 10 |
| VERIFY-190 | 2026-12-05 | Clang's Analyzer on Each Header's Own Functions Too: -analyzer-opt-analyze-headers in the clang-analyzer Job | 4 of 4 |
| VERIFY-189 | 2026-12-05 | armhf's Tests on GitHub's Arm Processor, in Its 32-bit State, Next to QEMU's Runs | 6 of 6 |
| VERIFY-188 | 2026-12-05 | The Alignment Checks QEMU's User Mode Makes at Each Emulated Target, and GitHub's Arm Processor; Run 1, a Probe | 5 of 9 |
| VERIFY-187 | 2026-12-05 | hashmap's Probe Loops Count Their Frames at the Entry: the Four Frame Goals Proved, With Every Pin They Move | 10 of 10 |
| VERIFY-186 | 2026-12-05 | The hmframe Probe's Run 3: Insert and Remove, as Committed and With Each Loop's Frame Counted at the Entry, Each Prover Alone | 4 of 6 |
| VERIFY-185 | 2026-12-05 | The hmframe Probe's Run 2: Each Loop's Frame Counted at the Entry, in Copies, on Every Goal of Insert and Remove | 8 of 8 |
| VERIFY-184 | 2026-12-05 | The Four Frame Goals of frama-c-hashmap, Printed: What WP Asks of Insert's and Remove's Loops, and One Repair Tried in a Copy | 8 of 9 |
| VERIFY-183 | 2026-12-04 | The Idioms Catalogue Rebuilt: Two Units, Two ACSL Built-ins and Six Files It Had Missed | 1 of 1 |
| VERIFY-182 | 2026-12-04 | 64-bit MSVC's Population Count Takes the Portable Code: __popcnt64 Is Unpredictable Without POPCNT | 5 of 5 |
| VERIFY-181 | 2026-12-04 | The README's Certification Badges: EN 50716 for Rail, IEC 60880 and IEC 62138 for Nuclear | 1 of 1 |
| VERIFY-180 | 2026-12-04 | 32-bit MSVC's Stack Keeps 4 Bytes: hashmap_init Counts a Slot's 8 as 4 There, and the MSVC Legs' Tests Get a Time Limit | 7 of 7 |
| VERIFY-179 | 2026-12-04 | 32-bit Windows With MSVC: a Win32 Leg, bits.h's Intrinsics at x64 Only, and lifetime.h's Increment at x86 | 6 of 7 |
| VERIFY-178 | 2026-12-04 | A Freestanding Build Takes strlen From Its Environment and Has No Heap: 74 of the 86 Headers, Held | 8 of 8 |
| VERIFY-177 | 2026-12-03 | CANON_FREESTANDING: Canon-C Without a C Library, and the Headers That Need None, Held in CI | 9 of 9 |
| VERIFY-176 | 2026-12-03 | frama-c-hashmap Pinned at 4731 / 4777, the Count VERIFY-175's Run Measured | 4 of 4 |
| VERIFY-175 | 2026-12-03 | hashmap_insert's is_new_key Removed: a Variable Never False, and the Eight Proof Goals Its Branch Split Off | 5 of 8 |
| VERIFY-174 | 2026-12-03 | CompCert at rv32-linux: `file_test` Joins the Tests picolibc's `errno` Keeps Out | 4 of 4 |
| VERIFY-173 | 2026-12-03 | Issue #11: The One Error Set Grows, `ERR_EMPTY` and `file.h`'s `errno` | 11 of 13 |
| VERIFY-172 | 2026-12-02 | The Old Backlog's Stale Text Corrected: Comments Only, No Line Moved | 11 of 11 |
| VERIFY-171 | 2026-12-02 | 13 · Prover Agreement Runs the Units Whose Pinned Names Change | 8 of 9 |
| VERIFY-170 | 2026-12-02 | 9 · Probes Starts Each Probe on What Its Steps Name | 6 of 6 |
| VERIFY-169 | 2026-12-02 | Every Workflow's List Held to Its Jobs, 9's Next | 3 of 3 |
| VERIFY-168 | 2026-12-02 | 8 · Records Holds Workflows 1 to 6 to the Files Their Jobs Read | 3 of 3 |
| VERIFY-167 | 2026-12-02 | Each of Workflows 1 to 6 Starts on the Files Its Jobs Read | 3 of 3 |
| VERIFY-166 | 2026-12-02 | skip_ws_empty Checks Its Pointer Before It Reads | 3 of 3 |
| VERIFY-165 | 2026-12-01 | A Test Stops at a Failed Expectation That the Next Lines Build On | 4 of 5 |
| VERIFY-164 | 2026-12-01 | bitset_test's MinGW Switch After Its Target | 3 of 3 |
| VERIFY-163 | 2026-12-01 | A Contract's Handler, Then abort(): The Call Does Not Return | 9 of 10 |
| VERIFY-162 | 2026-12-01 | Eva's Pins Follow core/pool.h's Lines | 3 of 3 |
| VERIFY-161 | 2026-12-01 | pool_init Writes the Pool Only Once Its Reservation Is Made | 9 of 10 |
| VERIFY-160 | 2026-12-01 | Clang's Static Analyzer, Every Default Checker, Its Findings Pinned | 3 of 3 |
| VERIFY-159 | 2026-11-30 | The Compilers' Analyzers' Findings Read, Argued and Pinned | 4 of 4 |
| VERIFY-158 | 2026-11-30 | Infer, Perforce QAC and Klocwork Planned in the README | 1 of 1 |
| VERIFY-157 | 2026-11-30 | MSVC's Code Analysis on Every Test, Report Only | 1 of 1 |
| VERIFY-156 | 2026-11-30 | GCC's Static Analyzer on Every Test, Report Only | 3 of 3 |
| VERIFY-155 | 2026-11-30 | CompCert 3.18 on FreeBSD | 2 of 2 |
| VERIFY-154 | 2026-11-30 | CompCert 3.18 Under Cygwin, Coq Pinned at 8.16.1 | 3 of 3 |
| VERIFY-153 | 2026-11-30 | CompCert 3.18 Under Cygwin | 2 of 3 |
| VERIFY-152 | 2026-11-30 | MinGW's setjmp Since mingw-w64 r757: contract_test Without Windows' Unwinding | 3 of 3 |
| VERIFY-151 | 2026-11-30 | CompCert at AArch64 Linux on an Arm Processor, Its Outcome Pinned | 2 of 3 |
| VERIFY-150 | 2026-11-30 | CompCert at AArch64 Linux on an Arm Processor, beside QEMU | 4 of 4 |
| VERIFY-149 | 2026-11-29 | Apple Silicon's Outcome under CompCert 3.18 Held, and Each AArch64 Prelude Read | 3 of 4 |
| VERIFY-148 | 2026-11-29 | CompCert 3.18 at macOS, Both Legs | 3 of 4 |
| VERIFY-147 | 2026-11-29 | CompCert 3.18 in the Five Linux Jobs, Its Archive the Pin | 4 of 4 |
| VERIFY-146 | 2026-11-29 | FreeBSD's Three Configurations Held to VERIFY-145's Outcomes | 3 of 3 |
| VERIFY-145 | 2026-11-29 | CompCert at FreeBSD under Each Configuration Issue #9 Names, Measured | 6 of 6 |
| VERIFY-144 | 2026-11-29 | CompCert at x86-64 under Each Configuration Issue #9 Names, Its Preprocessing Compared | 5 of 5 |
| VERIFY-143 | 2026-11-28 | util/time.h Renamed util/stopwatch.h, and a Check of the Headers' Names | 3 of 3 |
| VERIFY-142 | 2026-11-28 | MSP430's Large Model: checked_test Pinned for Its Assembler, and the Assembler Probed | 4 of 4 |
| VERIFY-141 | 2026-11-28 | core/primitives/checked.h to Tier 0, Its Size Multiplications by Its Fallback at a 20-bit size_t | 6 of 7 |
| VERIFY-140 | 2026-11-28 | core/primitives/limits.h Split into types.h, sizes.h and ptr.h, and Removed | 3 of 4 |
| VERIFY-139 | 2026-11-27 | CompCert at x86_32-bsd Held to Its Pin | 3 of 3 |
| VERIFY-138 | 2026-11-27 | CompCert at x86_32-bsd, on FreeBSD's 32-Bit Libraries, Run 1 Measuring | 6 of 6 |
| VERIFY-137 | 2026-11-27 | CompCert at x86_64-bsd Held to Its Pin; the Tests at -m32 on FreeBSD's 32-Bit Libraries | 7 of 7 |
| VERIFY-136 | 2026-11-27 | CompCert at x86_64-bsd: Every Test, the Helper Kept from the Tests' Names | 5 of 5 |
| VERIFY-135 | 2026-11-27 | CompCert at x86_64-bsd, with bash for Rocq's Build | 5 of 7 |
| VERIFY-134 | 2026-11-27 | CompCert at x86_64-bsd, in FreeBSD 15.1 | 3 of 6 |
| VERIFY-133 | 2026-11-26 | The Tests on FreeBSD 15.1, with Its Own Clang, in FreeBSD's VM Image | 5 of 5 |
| VERIFY-132 | 2026-11-26 | CompCert under Cygwin Held to Its Pin | 4 of 4 |
| VERIFY-131 | 2026-11-26 | CompCert under Cygwin, newlib's `<stdint.h>` Read First | 6 of 6 |
| VERIFY-130 | 2026-11-26 | CompCert under Cygwin, zarith's DLL on OCaml's Search Path | 7 of 8 |
| VERIFY-129 | 2026-11-26 | CompCert under Cygwin, with dune Pinned at 3.22.2 | 4 of 7 |
| VERIFY-128 | 2026-11-26 | CompCert at `x86_64-cygwin`, Built Natively in Cygwin | 4 of 7 |
| VERIFY-127 | 2026-11-25 | The Cygwin Job Given Cygwin's Make, Its Tools Checked | 6 of 6 |
| VERIFY-126 | 2026-11-25 | The Tests on Windows under Cygwin, with Cygwin's GCC | 3 of 5 |
| VERIFY-125 | 2026-11-25 | CompCert on macOS Given a Header First, for Apple's NAN and va_list | 6 of 6 |
| VERIFY-124 | 2026-11-25 | CompCert on macOS Held at Run 1's Outcome, and Its Failures Diagnosed | 6 of 6 |
| VERIFY-123 | 2026-11-25 | CompCert on macOS, Apple Silicon and Intel, Run 1 Measuring; Apple Clang's Tests on Intel macOS | 3 of 5 |
| VERIFY-122 | 2026-11-25 | CompCert at `armeb-linux` Held to Its Pin | 4 of 4 |
| VERIFY-121 | 2026-11-24 | Big-Endian 32-Bit Arm Linux: GCC's Tests under qemu-user, with a Toolchain Built from Ubuntu's Source Packages, and CompCert's `armeb-linux`, Run 1 Measuring | 4 of 4 |
| VERIFY-120 | 2026-11-24 | CompCert at `ppc-eabi` Held to Its Pin, newlib's `__func__` Undone for ccomp | 4 of 4 |
| VERIFY-119 | 2026-11-24 | Bare-Metal 32-Bit PowerPC: GCC's Tests under GDB's Simulator, Held to Pins, and CompCert's `ppc-eabi`, Run 1 Measuring | 5 of 5 |
| VERIFY-118 | 2026-11-24 | A Page at a Glance: What Is Tested, Built and Proved, on Which Targets | 3 of 3 |
| VERIFY-117 | 2026-11-24 | CompCert on Bare-Metal Arm Held to Its Pins, Each Log's Errors Printed; the Plans of 2026-11-23 Written Down | 5 of 5 |
| VERIFY-116 | 2026-11-23 | CompCert 3.17 on Bare-Metal Arm: Cortex-A9 with Both ABIs, Cortex-R5F, Cortex-M7 and ARM1176 on QEMU, with picolibc; Run 1 Measuring | 5 of 5 |
| VERIFY-115 | 2026-11-23 | CompCert at Its Six Targets Held to Their Pins: `-U__REDIRECT` at 32-Bit Arm, and `core/primitives` on the Quote Path | 5 of 5 |
| VERIFY-114 | 2026-11-23 | CompCert 3.17 at Six More Targets: 32-Bit Arm, AArch64, PowerPC 32, x86 and RISC-V 64 Linux under qemu-user, and RISC-V 32 Compiled Only; Run 1 Measuring | 6 of 6 |
| VERIFY-113 | 2026-11-23 | The Tests on Bare-Metal Cortex-R5F and Cortex-R52, on QEMU's Models of the Two Cores | 5 of 5 |
| VERIFY-112 | 2026-11-22 | The Tests on 32-Bit Arm Linux (armhf) under qemu-user: Armv7-A, Thumb-2, Hard Float, and `lifetime.h`'s 64-Bit Atomic Lock-Free, No Test Linked with libatomic | 5 of 5 |
| VERIFY-111 | 2026-11-22 | RX Without Its FPU Links the Libraries Built Without It: the Link Traced, the FPU's Instructions Counted in the Libraries and in Every Binary | 3 of 4 |
| VERIFY-110 | 2026-11-22 | Finite Math, Refused: `compare.h` and `random.h` Name It with an `#error`, `CANON_ALLOW_FINITE_MATH` to Build Anyway | 4 of 5 |
| VERIFY-109 | 2026-11-22 | The README's Examples, Built: Usage Run, Each Example Compiled as Shown; Four That Did Not Include What They Used | 3 of 3 |
| VERIFY-108 | 2026-11-22 | dsPIC and PIC24's Core, Enforced: XC-DSC's SHA-256 Pinned and Cached, Its Probe as Pinned, the Platform Tiers Held | 6 of 6 |
| VERIFY-107 | 2026-11-22 | dsPIC and PIC24's Core, with Microchip's XC-DSC 4.00, Fetched from Microchip: the Platform Tiers at a 16-bit `size_t`, Run 1 Measuring | 8 of 8 |
| VERIFY-106 | 2026-11-21 | ARC Compiled For: ARCv2 EM and HS and ARCompact, with GCC and newlib Built from Ubuntu's Source Packages; Nothing Runs, for Want of a Simulator | 5 of 5 |
| VERIFY-105 | 2026-11-21 | Infineon TriCore Waits for a Compiler: the Vendors' Free Compilers Behind Their Registrations, a Community GCC Not Taken | 2 of 2 |
| VERIFY-104 | 2026-11-21 | Renesas RL78 Not Supported, for Now: GCC 13.3's `double` Has 32 Bits, and No Option Makes It 64 | 2 of 2 |
| VERIFY-103 | 2026-11-21 | The README's Examples Follow Its Own Rules: Option and Result Made as They Are Meant to Be, Failures as Named Errors; "Not Supported" Stated as the Current Design's Limit (Issue #14) | 2 of 2 |
| VERIFY-102 | 2026-11-21 | The Tests on Renesas RX under GDB's Simulator, with Its FPU, without It, and with Big-Endian Data; MSP430's `tmpfile()` and Corrected crt Files Linked, RX's Debug without `-g` | 6 of 6 |
| VERIFY-101 | 2026-11-20 | The Tests on Renesas RH850 under GDB's Simulator, with GCC and newlib Built from Ubuntu's Source Packages; newlib's V850 `_open` Replaced, and `memory_test`'s Alignment Fixed | 8 of 12 |
| VERIFY-100 | 2026-11-20 | Architectures That Wait for a Compiler: a Standing Rule, and S12, PowerPC e200 and SHARC+ under It | 2 of 2 |
| VERIFY-099 | 2026-11-20 | The Tests on Bare-Metal AArch64 under QEMU: Cortex-A78AE and Cortex-R82, with picolibc, Enforced from Run 1 | 6 of 6 |
| VERIFY-098 | 2026-11-20 | MSP430's Tests Get a `tmpfile()` in Memory, `diag_test` and `log_test` Unpinned | 6 of 6 |
| VERIFY-097 | 2026-11-20 | MSP430's Pins Enforced, Three Tests' Arithmetic Fixed at a 16-Bit `int`, and a File Probe for the Two That Time Out | 6 of 6 |
| VERIFY-096 | 2026-11-20 | The Tests on MSP430X under the GDB Simulator, at a 16-Bit `int`: TI's GCC, the Small and Large Memory Models, Run 1 Report-Only | 8 of 9 |
| VERIFY-095 | 2026-11-19 | The Tests on Big-Endian 32-Bit PowerPC under qemu-user, and the Tests Linked with libatomic Where `lifetime.h`'s 64-Bit Atomic Needs It | 6 of 6 |
| VERIFY-094 | 2026-11-19 | Analog Devices' SHARC in "Not Supported": a 32-Bit `char` before SHARC+, and on SHARC+ Built for Words | 2 of 2 |
| VERIFY-093 | 2026-11-19 | The Embedded and Cortex-M Jobs Install Their Packages from the Actions Cache, or from Canonical's Archive before Azure's Mirror | 5 of 5 |
| VERIFY-092 | 2026-11-19 | The Test at `usize`'s Maximum Is Compiled at Every Width, and Checks that Each Header's Conversion Holds a `usize` | 3 of 4 |
| VERIFY-091 | 2026-11-19 | The Library Prints a Size without C99's `%zu`: `%lu` Where `size_t` Has 32 Bits or Fewer, `%llu` Where It Is Wider | 9 of 9 |
| VERIFY-090 | 2026-11-19 | MSVC 19.52's C4789 on `smallvec_test`'s Out-of-Bounds Insert: a False Positive, Silenced in the Test | 4 of 4 |
| VERIFY-089 | 2026-11-18 | The Tests Run on Cortex-M0+ and Cortex-M4 under QEMU, with newlib and picolibc, at CMake's Four Build Types; Run 1, Report-Only | 21 of 22 |
| VERIFY-088 | 2026-11-18 | WP's Smoke Tests Made a Check: `16 · Smoke tests` Runs Them on Each Unit a Push Can Affect, Against Pins of What Fails; Run 1, Report-Only | 13 of 14 |
| VERIFY-087 | 2026-11-17 | WP's Smoke Tests on the 27 Proof Units: Whether a Proof Rests on Hypotheses That Contradict Each Other, Where WP Proves Everything; Run 1, a Probe | 31 of 34 |
| VERIFY-086 | 2026-11-16 | Frama-C's MetAcsl: Two of the Library's Cross-Cutting Rules, the Contract Handler Written by Its Setter Alone and the Heap Called Only Where Documented, Proved by WP on Every Unit; Run 1, Report-Only | 18 of 27 |
| VERIFY-085 | 2026-11-16 | Frama-C's Aorai: Three of the Library's Call-Order Rules as Automata, Checked by Eva on the Programs That Use Them and on Programs That Keep and Break Each, and Measured Under WP by a Probe; Run 1, Report-Only | 23 of 40 |
| VERIFY-084 | 2026-11-16 | compare.h's 24 Comparators as Total Orders: Reflexive, Antisymmetric and Transitive, Proved of Their Code Through Wrappers Whose Calls Are Inlined; Run 1, a Probe | 20 of 21 |
| VERIFY-083 | 2026-11-15 | Frama-C's E-ACSL: the 26 Programs Check Their Annotations as They Run; Run 1, Report-Only | 29 of 30 |
| VERIFY-082 | 2026-11-15 | Frama-C's MdR: the Properties Eva Leaves Open, as SARIF, in GitHub's Code Scanning; Run 1, Report-Only | 24 of 27 |
| VERIFY-081 | 2026-11-14 | Frama-C's Metrics: Each Function's Complexity, Header by Header, Pinned; Run 1, Report-Only | 9 of 9 |
| VERIFY-080 | 2026-11-14 | What a Push Starts: the Pointer Probe Watches Every Unit's Headers, 1 to 6 Ignore probes.yml, and which_workflows.py Names the Eva Programs That Read Macro Bodies | 3 of 3 |
| VERIFY-079 | 2026-11-14 | vec_int_extend_from_range's Two Slow Goals: Three Assertions, or Invariant 5 Over Values No Store Changes; Run 1, a Probe | 20 of 28 |
| VERIFY-078 | 2026-11-14 | frama-c-hashmap's Agreement Pins After VERIFY-077's Renames: hashmap_remove_valid_ensures Parts 19 and 23 | 4 of 4 |
| VERIFY-077 | 2026-11-13 | CERT C on the Library's Code: clang-tidy's 19 CERT Checks in CI, Five Reserved Names Renamed, DIAG_PUSH_FMT's snprintf Checked, and docs/cert-cwe.md | 8 of 9 |
| VERIFY-076 | 2026-11-13 | clang-tidy Reads the Library's Headers: a Header Filter, Five Macro Arguments Parenthesized, and MISRA-DEV-012's Sites Marked for bugprone-macro-parentheses | 6 of 8 |
| VERIFY-075 | 2026-11-13 | An AUTOSAR Classic Adapter: the Platform's Types Checked Against Canon-C's, Error and bool Converted, and a Failed Contract Check Reported to DET, Then the Project's Safe State | 6 of 6 |
| VERIFY-074 | 2026-11-13 | file_write_all_atomic Replaces the File on Windows: MoveFileExA with MOVEFILE_REPLACE_EXISTING | 6 of 6 |
| VERIFY-073 | 2026-11-12 | diag_push's Contract Kept Whole: the Earlier Frames, a Renderable New Frame, and a Shift WP Can Follow; Run 1, a Probe | 35 of 44 |
| VERIFY-072 | 2026-11-12 | random.h's Ranges Fixed: The Full i32 Range, Spans Above 2^31, and Float Ranges That Never Return max | 6 of 6 |
| VERIFY-071 | 2026-11-12 | The Implementation-Defined Behaviours Canon-C Relies On (MISRA C:2012 Directive 1.1) | 6 of 6 |
| VERIFY-070 | 2026-11-12 | Code Size and Build Cost, Header by Header, Run 1: Measured, Report-Only | 18 of 18 |
| VERIFY-069 | 2026-11-12 | Each Header Alone, With and Without CANON_NO_GNU_EXTENSIONS, and data/hashmap/'s Five | 5 of 5 |
| VERIFY-068 | 2026-11-11 | MISRA C:2012 Enforced With Deviations, Run 1: Each of the 66 Findings Fixed or Argued, Report-Only | 23 of 23 |
| VERIFY-067 | 2026-11-11 | arena_can_fit Without \let: Frama-C 29's Eva Error Avoided, the Contract's Meaning Kept | 9 of 9 |
| VERIFY-066 | 2026-11-10 | Eva on Programs That Use Canon-C: One Program per Verified Unit, at the Proofs' Ten Machine Models, Report-Only | 46 of 50 |
| VERIFY-065 | 2026-11-09 | Prover Agreement on Every Push That Can Change It: The Units a Push Affects, Each Prover Alone, Pinned | 17 of 23 |
| VERIFY-064 | 2026-11-09 | Prover Agreement: Each Unit Proved Once With Each Prover Alone, as a Probe | 4 of 4 |
| VERIFY-063 | 2026-11-09 | The Callers' Contexts Kept With Their Argument; Borrow's Handles Require Their Source to Still Exist | 5 of 6 |
| VERIFY-062 | 2026-11-07 | VERIFY-057's I, R, T and V Decided; Phase A, a Container's Pointer Is NULL Exactly When Its Capacity Is 0 | 23 of 26 |
| VERIFY-061 | 2026-11-06 | bits.h's Twelve Residuals in Coq; Phase A, the Goals | 28 of 31 |
| VERIFY-060 | 2026-11-05 | core/ Proved at 32-bit Arm and RISC-V; Phase A, the Machine Models | 33 of 39 |
| VERIFY-059 | 2026-11-04 | ptr.h's Bounds Checks Compare Addresses and State Their Result; checked.h's Dead Branch; contract.h's Table | 6 of 6 |
| VERIFY-058 | 2026-11-04 | Pointer Arithmetic Kept in Its Object: ptr.h's Offsets State Their Bound, and Their Callers Owe It | 6 of 6 |
| VERIFY-057 | 2026-11-03 | Pointer Arithmetic Outside Its Object: Every Unit Run With -warn-invalid-pointer, as a Probe | 8 of 8 |
| VERIFY-056 | 2026-11-03 | hashmap's remove: the Last Slot of a Full Map, a Decrement Below Zero, and insert's Missing Loop Invariant | 12 of 12 |
| VERIFY-055 | 2026-11-02 | data/hashmap/, the Twenty-Fifth Unit: Contracts for Safety, Frames and len; the Robin Hood Order Not Claimed | 5 of 5 |
| VERIFY-054 | 2026-11-02 | data/hashmap/, Before Any Proof: an Unchecked Alignment, and Four Documented Paths That Never Compiled | 8 of 8 |
| VERIFY-053 | 2026-11-01 | data/convenience/, Light Treatment: Five Memory-Safety Defects in dynvec, smallvec and dynstring | 5 of 5 |
| VERIFY-052 | 2026-10-31 | data/array.h, the Twenty-Fourth Unit: a Self-Copy That Was Undefined, and a Byte-View Residual Predicted by Name | 8 of 8 |
| VERIFY-051 | 2026-10-31 | data/queue.h, Light Treatment — an Aliasing Precondition Missing From queue and deque | — |
| VERIFY-050 | 2026-10-31 | CI Reorganised: Numbered Workflows, One Proof File per Layer, Results as Annotations | 5 of 5 |
| VERIFY-049 | 2026-10-31 | data/stack.h, the Twenty-Third Unit; and the Separate-Compilation Path, Which Had Never Compiled | 7 of 9 |
| VERIFY-048 | 2026-10-30 | picolibc, RISC-V and AVR: the Embedded Claims, Widened | — |
| VERIFY-047 | 2026-10-30 | WP at the LLP64 Machine Model (64-bit Windows) | — |
| VERIFY-046 | 2026-10-29 | Bare-Metal Arm: a Compile Check for the README's Embedded Claims | — |
| VERIFY-045 | 2026-10-29 | Big-Endian: the First Byte-Order Target | 2 of 2 |
| VERIFY-044 | 2026-10-29 | C23: Canon-C Did Not Compile Under the Current Standard | 4 of 4 |
| VERIFY-043 | 2026-10-28 | Platform Axes, Part 1 — musl and Linux AArch64 Join the Matrix | 4 of 4 |
| VERIFY-042 | 2026-10-27 | vec_fmt.h, the Twenty-First Unit: Elements Dropped From the Middle, and Two Blocks Predicted Needed | 12 of 12 |
| VERIFY-041 | 2026-10-26 | vec_range.h, the Twentieth Unit: Two Unstated Obligations Found by Probe, and a Loop in a Macro Body Verified Under -CC From the Start | 14 of 15 |
| VERIFY-040 | 2026-10-20 | Needed or Only Written — the Nine Blocks First Needed After Module 12, Each Put to the Change Its Retirement Names | — |
| VERIFY-039 | 2026-10-08 | Making Every Filing Explicit — G1: vec's Out-Parameters Are Not Separated From the Buffer; Two Frame Postconditions Are False and Misfiled | — |
| VERIFY-038 | 2026-10-08 | Scoring VERIFY-037 — Unscored, Its Premise Refuted: option's Contracts State Zero With an Integer Literal; Re-registered With an Aggregate Variant | — |
| VERIFY-037 | 2026-10-08 | vec and option at a Struct Type: Extending the Catalogue the §4.3 Test Is Measured Against | — |
| VERIFY-036 | 2026-10-05 | Four Arguments Read Against Their Code — Three More Blocks Defective, One Defective Twice | — |
| VERIFY-035 | 2026-10-03 | stringbuf.h Enforced — Module 19 Closes With Zero Own Residuals and Zero New Argument Blocks | — |
| VERIFY-034 | 2026-10-03 | Scoring VERIFY-033 — The Frame Closes A2; Every Prediction Holds Except the Count, Which Was Off by Exactly ×5 | — |
| VERIFY-033 | 2026-10-03 | arena.h's Allocators State Their Frame: One Missing Fact, Three stringbuf Goals, Six Pins | — |
| VERIFY-032 | 2026-10-03 | Scoring VERIFY-031 After Run 2 — Five Held, Three Failed, One Open; Every Planted Defect Found Where Named, and the Blind Spot Stayed Blind | — |
| VERIFY-031 | 2026-10-02 | stringbuf.h, the Nineteenth Unit: Three Defects Demonstrated Before Any Contract, One the Prover Cannot See | — |
| VERIFY-030 | 2026-09-29 | range.h Enforced — Zero Own Residuals, 36 Inherited by Name, and P1 Survives Its First Prospective Test (Not Unaided) | — |
| VERIFY-029 | 2026-09-28 | range.h Runs 1–2 Scored — Inheritance Held Exactly, Own Proofs Did Not; a Buffer Overflow Downstream; Run 3 Pre-Registered | — |
| VERIFY-028 | 2026-09-26 | range.h, the Eighteenth Unit: Two Defects Demonstrated Before Any Contract, and a Prediction of Zero New Arguments | — |
| VERIFY-027 | 2026-09-19 | Scoring VERIFY-026 Row 1 — ptr_align_up States Its Result, Thirteen Arena Goals Close, and the Pre-registration Misattributed Nine of Them | — |
| VERIFY-026 | 2026-09-18 | Which of the Eight Pedantic-Assigns Functions Close Downstream Goals When Their Result Is Stated | — |
| VERIFY-023 | 2026-09-06 | Four Address Helpers State Their Result, and Twenty-Four Residuals in Five Modules Turn Out to Have Been Misattributed (ptr.h) | — |
| VERIFY-025 | 2026-09-16 | Contracts Move Into the Macro Bodies — a Two-Letter Preprocessor Flag Removes a Premise That Three Documents Called a Property of the Language (slice, result, option, borrow, vec, deque) | — |
| VERIFY-022 | 2026-09-07 | A Heap Verified in Place, an Information Horizon Closed by a `calls` Clause, and Three Count Predictions Refuted in a Row (priority_queue.h) | — |
| VERIFY-021 | 2026-09-02 | An Instrument Verified, and a Frame Clause That Cannot Be Written (lifetime.h, ladder level 4 only) | — |
| VERIFY-020 | 2026-08-27 | Specification-Strength Inheritance, and a Prover-Load-Bearing Redundancy Twice (bitset, fifth driver-verified module, third data/-layer module) | — |
| VERIFY-019-M | 2026-08-15 | Memory-Model Invariance of the deque Proof (Typed vs Typed+Cast) | — |
| VERIFY-019 | 2026-08-15 | Zero Core-Substrate Inheritance and a Memory-Model-Invariant Proof (deque, fourth driver-verified module, second data/-layer module) | — |
| VERIFY-018 | 2026-07-12 | Inherited Mega-TU Surface Plus Macro-Body-Loop, Element-Transfer, Bridging, and Allocation-Model Residuals (vec, third driver-verified module, first data/-layer module) | — |
| VERIFY-017 | 2026-07-08 | libc Byte-View and Inherited Residuals, Plus Trusted Stdio Axioms (diag.h, fifth semantics/ module, verified in place) | — |
| VERIFY-016 | 2026-07-05 | Inherited-Substrate and memcmp-Danglingness Residuals (borrow.h, fourth semantics/ module, verified in place) | — |
| VERIFY-015 | 2026-07-03 | Function-Pointer-Dispatch and Inherited Residuals, Plus Union-Model Hypothesis (result, second driver-verified module) | — |
| VERIFY-014 | 2026-06-27 | Function-Pointer-Dispatch and Inherited Residuals (option, first driver-verified module) | — |
| VERIFY-013 | 2026-09-02 | No Deviation to Record (error.h, and why this entry exists at all) | — |
| VERIFY-012 | 2026-06-13 | Contract-Strengthening Closure of Initialization Preconditions (slice.h, memory.h, and downstream) | — |
| VERIFY-011 | 2026-06-06 | WP Limitations Inherited from Substrate Plus region_end Opaque-Hook-Dispatch Residuals (region.h) | — |
| VERIFY-010 | 2026-05-29 | WP Limitations Inherited from Substrate Plus pool_invariant Arithmetic and ptr_elem Cascade Residuals (pool.h) | — |
| VERIFY-009 | 2026-05-24 | WP Limitations Inherited from Substrate Plus ptr_span/Arithmetic-Chain Residuals (arena.h) | — |
| VERIFY-008 | 2026-05-09 | WP Limitations on Allocation, Alignment, and libc Boundary (memory.h) | — |
| VERIFY-007 | 2026-05-02 | WP Limitations on libc Boundary (slice.h) | — |
| VERIFY-006 | 2026-04-23 | Manually Discharged Goals (ptr.h) | — |
| VERIFY-005 | 2026-04-18 | WP Memory Model Override (compare.h) | — |
| VERIFY-004 | 2026-04-17 | Weakened Specs (bits.h — CLZ, CTZ, popcount) | — |
| VERIFY-003 | 2026-04-17 | WP Timeout Goals (bits.h) | — |
| VERIFY-002 | 2026-04-17 | Manually Discharged Goals (checked.h) | — |
| VERIFY-001 | 2026-04-17 | Compiler Intrinsic Path Not Verified | — |

<!-- trace.py: end -->
