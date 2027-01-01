// Copyright 2023 Google LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "chromobius/graph/collect_atomic_errors.h"

#include <algorithm>
#include <optional>

#include "gtest/gtest.h"

using namespace chromobius;

static const std::vector<ColorBasis> NODE_COLORS{
    ColorBasis{.color = R, .basis = X},
    ColorBasis{.color = G, .basis = X},
    ColorBasis{.color = B, .basis = X},
    ColorBasis{.color = R, .basis = Z},
};

/// Collects atomic errors, verifying the result is the same for all orderings of the given error instructions.
static std::map<AtomicErrorKey, obsmask_int> collect_from_all_orderings(std::vector<std::string> errors) {
    std::sort(errors.begin(), errors.end());
    std::optional<std::map<AtomicErrorKey, obsmask_int>> result;
    do {
        std::string text;
        for (const auto &e : errors) {
            text += e + "\n";
        }
        auto actual = collect_atomic_errors(stim::DetectorErrorModel(text.c_str()), NODE_COLORS);
        if (!result.has_value()) {
            result = actual;
        }
        EXPECT_EQ(actual, *result) << text;
    } while (std::next_permutation(errors.begin(), errors.end()));
    return *result;
}

using Atoms = std::map<AtomicErrorKey, obsmask_int>;

TEST(collect_atomic_errors, basic) {
    ASSERT_EQ(collect_from_all_orderings({}), (Atoms{}));
    ASSERT_EQ(
        collect_from_all_orderings({
            "error(0.1) D0 L0",
            "error(0.1) D0 D1 L1",
            "error(0.1) D0 D1 D2 L2",
            "error(0.1) D0 D3 L3",  // Mixed basis.
            "error(0.1) L4",        // No symptoms.
        }),
        (Atoms{
            {AtomicErrorKey{0, BOUNDARY_NODE, BOUNDARY_NODE}, 0b001},
            {AtomicErrorKey{0, 1, BOUNDARY_NODE}, 0b010},
            {AtomicErrorKey{0, 1, 2}, 0b100},
        }));
}

TEST(collect_atomic_errors, keeps_most_likely_observables_of_parallel_errors) {
    for (const auto &[dets, key] : std::vector<std::pair<std::string, AtomicErrorKey>>{
             {"D0", AtomicErrorKey{0, BOUNDARY_NODE, BOUNDARY_NODE}},
             {"D0 D1", AtomicErrorKey{0, 1, BOUNDARY_NODE}},
             {"D0 D1 D2", AtomicErrorKey{0, 1, 2}},
         }) {
        ASSERT_EQ(
            collect_from_all_orderings({"error(0.32) " + dets, "error(0.00005) " + dets + " L0"}), (Atoms{{key, 0}}));
        ASSERT_EQ(
            collect_from_all_orderings({"error(0.00005) " + dets, "error(0.32) " + dets + " L0"}), (Atoms{{key, 1}}));
        ASSERT_EQ(
            collect_from_all_orderings({
                "error(0.1) " + dets,
                "error(0.3) " + dets + " L1",
                "error(0.2) " + dets + " L0",
            }),
            (Atoms{{key, 2}}));
    }
}

TEST(collect_atomic_errors, combines_probabilities_of_identical_errors) {
    // 0.1 combined with 0.1 is 0.18.
    ASSERT_EQ(
        collect_from_all_orderings({"error(0.1) D0 D1 D2 L0", "error(0.1) D0 D1 D2 L0", "error(0.17) D0 D1 D2"}),
        (Atoms{{AtomicErrorKey{0, 1, 2}, 1}}));
    ASSERT_EQ(
        collect_from_all_orderings({"error(0.1) D0 D1 D2 L0", "error(0.1) D0 D1 D2 L0", "error(0.19) D0 D1 D2"}),
        (Atoms{{AtomicErrorKey{0, 1, 2}, 0}}));
}

TEST(collect_atomic_errors, breaks_ties_independently_of_order) {
    ASSERT_EQ(
        collect_from_all_orderings({"error(0.1) D0 L1", "error(0.1) D0 L0"}),
        (Atoms{{AtomicErrorKey{0, BOUNDARY_NODE, BOUNDARY_NODE}, 1}}));

    // Combining probabilities in different orders can give slightly different floating point results.
    ASSERT_EQ(
        collect_from_all_orderings({
            "error(0.1) D0 L0",
            "error(0.2) D0 L0",
            "error(0.3) D0 L0",
            "error(0.1) D0 L1",
            "error(0.2) D0 L1",
            "error(0.3) D0 L1",
        }),
        (Atoms{{AtomicErrorKey{0, BOUNDARY_NODE, BOUNDARY_NODE}, 1}}));
}

TEST(collect_atomic_errors, zero_probability_errors_are_still_collected) {
    ASSERT_EQ(
        collect_from_all_orderings({"error(0) D0 L0"}), (Atoms{{AtomicErrorKey{0, BOUNDARY_NODE, BOUNDARY_NODE}, 1}}));
}
