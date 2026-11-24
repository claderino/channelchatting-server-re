// ============================================================================
// monitor/UnitTest.h -- built-in self-test used when <UNIT_TEST ENABLE="true">.
// The original runs GoogleTest here (REPORT_framework.md §2 step 2,
// REPORT_chatlogic.md §1.1 step 4); this reconstruction runs a small internal
// test set with no gtest dependency. Returns 0 on success, 1 on failure.
// ============================================================================
#pragma once

int UnitTest_Run();
