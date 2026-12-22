/******************************************************************************/
/*                                                                            */
/*  Copyright 2026 The ZZ Project                                             */
/*                                                                            */
/*  Licensed under the Apache License, Version 2.0 (the "License");           */
/*  you may not use this file except in compliance with the License.          */
/*  You may obtain a copy of the License at                                   */
/*                                                                            */
/*      http://www.apache.org/licenses/LICENSE-2.0                            */
/*                                                                            */
/*  Unless required by applicable law or agreed to in writing, software       */
/*  distributed under the License is distributed on an "AS IS" BASIS,         */
/*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  */
/*  See the License for the specific language governing permissions and       */
/*  limitations under the License.                                            */
/*                                                                            */
/******************************************************************************/

#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "onnxruntime_cxx_api.h"

int main(int argc, char** argv) {
  // 1. Initialize the ONNX Runtime environment
  Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "onnxruntime example");
  std::cout << "ONNX Runtime version: " << Ort::GetVersionString() << "\n\n";

  // 2. Create session options
  Ort::SessionOptions session_options;
  session_options.SetIntraOpNumThreads(1);
  session_options.SetGraphOptimizationLevel(
      GraphOptimizationLevel::ORT_ENABLE_BASIC);

  // 3. Load the ONNX model from a file
  //    Generate using the example //thirdparty/onnx:gen_test_model
  const std::filesystem::path model_path =
      (argc > 1) ? argv[1] : "add_graph.onnx";
  std::cout << "Loading model: " << model_path.string() << "\n";

  Ort::Session session(env, model_path.native().c_str(), session_options);
  std::cout << "Model loaded successfully\n";

  // 4. Query model metadata: input/output names and shapes
  Ort::AllocatorWithDefaultOptions allocator;

  const size_t num_inputs = session.GetInputCount();
  const size_t num_outputs = session.GetOutputCount();
  std::cout << "Model inputs:  " << num_inputs << "\n";
  std::cout << "Model outputs: " << num_outputs << "\n";

  // Collect input/output names
  std::vector<std::string> input_names;
  std::vector<std::string> output_names;

  for (size_t i = 0; i < num_inputs; ++i) {
    auto name = session.GetInputNameAllocated(i, allocator);
    std::cout << "  Input  " << i << ": " << name.get() << "\n";
    input_names.emplace_back(name.get());
  }
  for (size_t i = 0; i < num_outputs; ++i) {
    auto name = session.GetOutputNameAllocated(i, allocator);
    std::cout << "  Output " << i << ": " << name.get() << "\n";
    output_names.emplace_back(name.get());
  }
  std::cout << "\n";

  // 5. Prepare input tensors
  //    Our model expects two byte-sized tensors of shape [1, 10].
  constexpr int64_t batch_size = 1;
  constexpr int64_t num_elements = 10;
  const std::array<int64_t, 2> input_shape = {batch_size, num_elements};

  std::array<uint8_t, num_elements> input_a = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  std::array<uint8_t, num_elements> input_b = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  auto memory_info =
      Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);

  auto tensor_a = Ort::Value::CreateTensor<uint8_t>(
      memory_info, input_a.data(), input_a.size(), input_shape.data(),
      input_shape.size());

  auto tensor_b = Ort::Value::CreateTensor<uint8_t>(
      memory_info, input_b.data(), input_b.size(), input_shape.data(),
      input_shape.size());

  std::vector<const char*> input_name_ptrs;
  std::vector<const char*> output_name_ptrs;
  for (const auto& n : input_names) input_name_ptrs.push_back(n.c_str());
  for (const auto& n : output_names) output_name_ptrs.push_back(n.c_str());

  std::array<Ort::Value, 2> input_tensors{std::move(tensor_a),
                                          std::move(tensor_b)};

  // 6. Run the model
  std::cout << "Running the model for one set of inputs...\n";

  Ort::RunOptions run_options;
  auto output_tensors = session.Run(
      run_options, input_name_ptrs.data(), input_tensors.data(),
      input_tensors.size(), output_name_ptrs.data(), output_name_ptrs.size());

  // 7. Read output and verify correctness
  const uint8_t* output_data = output_tensors[0].GetTensorData<uint8_t>();
  auto type_info = output_tensors[0].GetTensorTypeAndShapeInfo();
  size_t output_count = type_info.GetElementCount();

  std::cout << "\nInputs:\n";
  std::cout << "  A = [";
  for (size_t i = 0; i < input_a.size(); ++i) {
    std::cout << (i ? ", " : "") << static_cast<unsigned int>(input_a[i]);
  }
  std::cout << "]\n";

  std::cout << "  B = [";
  for (size_t i = 0; i < input_b.size(); ++i) {
    std::cout << (i ? ", " : "") << static_cast<unsigned int>(input_b[i]);
  }
  std::cout << "]\n";

  std::cout << "\nOutput (A + B):\n";
  std::cout << "  C = [";
  for (size_t i = 0; i < output_count; ++i) {
    std::cout << (i ? ", " : "") << static_cast<unsigned int>(output_data[i]);
  }
  std::cout << "]\n";

  bool correct = true;
  for (size_t i = 0; i < num_elements; ++i) {
    if (output_data[i] != input_a[i] + input_b[i]) {
      correct = false;
      break;
    }
  }
  std::cout << "\nResult: "
            << (correct ? "Output matches expected"
                        : "Output DID NOT match expected")
            << "\n";

  return correct ? 0 : 1;
}
