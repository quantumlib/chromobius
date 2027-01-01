/*
 * Copyright 2023 Google LLC
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef _CHROMOBIUS_COLLECT_ATOMIC_EDGES_H
#define _CHROMOBIUS_COLLECT_ATOMIC_EDGES_H

#include <map>
#include <span>

#include "chromobius/datatypes/atomic_error.h"
#include "chromobius/datatypes/color_basis.h"
#include "stim.h"

namespace chromobius {

/// Finds the basic errors that more complex errors can be decomposed into.
///
/// When several errors have the same symptoms but flip different observables, the
/// most likely observable flip is kept. Identical errors (same symptoms and same
/// observables) have their probabilities combined before making this comparison.
/// Ties are broken in favor of the smallest observable mask. The result doesn't
/// depend on the order of the errors in the dem.
///
/// Args:
///     dem: The detector error model to read errors from.
///     node_colors: Previously collected color and basis data, indexed by detector id.
///
/// Returns:
///     A map from the symptoms of each atomic error to the observables it flips.
std::map<AtomicErrorKey, obsmask_int> collect_atomic_errors(
    const stim::DetectorErrorModel &dem, std::span<const ColorBasis> node_colors);

/// Converts a stim::DemInstruction into a list of detection events and an obs mask.
void extract_obs_and_dets_from_error_instruction(
    stim::DemInstruction instruction,
    stim::SparseXorVec<node_offset_int> *out_xor_detectors_buffer,
    obsmask_int *out_obs_flip,
    std::span<const ColorBasis> node_colors);

AtomicErrorKey extract_atomic_errors_from_dem_error_instruction_dets(
    std::span<const node_offset_int> dets,
    obsmask_int obs_flip,
    std::span<const ColorBasis> node_colors,
    std::map<AtomicErrorKey, obsmask_int> *out_atomic_errors);

}  // namespace chromobius

#endif
