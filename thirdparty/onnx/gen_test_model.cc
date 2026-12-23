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

#include <fstream>
#include <iostream>

#include "onnx/checker.h"
#include "onnx/onnx-ml-proto3.pb.h"

int main() {
  onnx::ModelProto model;
  model.set_ir_version(onnx::IR_VERSION);
  auto* opset_import = model.add_opset_import();
  opset_import->set_version(13);

  auto* graph = model.mutable_graph();
  graph->set_name("add_graph");

  auto* add_op = graph->add_node();
  add_op->set_op_type("Add");
  add_op->add_input("a");
  add_op->add_input("b");
  add_op->add_output("c");

  auto* input1 = graph->add_input();
  input1->set_name("a");
  auto* type_proto1 = input1->mutable_type();
  auto* tensor_type1 = type_proto1->mutable_tensor_type();
  tensor_type1->set_elem_type(onnx::TensorProto::UINT8);
  auto* shape1 = tensor_type1->mutable_shape();
  auto* dim1 = shape1->add_dim();
  dim1->set_dim_value(1);
  auto* dim2 = shape1->add_dim();
  dim2->set_dim_value(10);

  auto* input2 = graph->add_input();
  input2->set_name("b");
  auto* type_proto2 = input2->mutable_type();
  auto* tensor_type2 = type_proto2->mutable_tensor_type();
  tensor_type2->set_elem_type(onnx::TensorProto::UINT8);
  auto* shape2 = tensor_type2->mutable_shape();
  dim1 = shape2->add_dim();
  dim1->set_dim_value(1);
  dim2 = shape2->add_dim();
  dim2->set_dim_value(10);

  auto* output = graph->add_output();
  output->set_name("c");
  auto* type_proto3 = output->mutable_type();
  auto* tensor_type3 = type_proto3->mutable_tensor_type();
  tensor_type3->set_elem_type(onnx::TensorProto::UINT8);
  auto* shape3 = tensor_type3->mutable_shape();
  dim1 = shape3->add_dim();
  dim1->set_dim_value(1);
  dim2 = shape3->add_dim();
  dim2->set_dim_value(10);

  onnx::checker::check_model(model);

  std::ofstream model_file("add_graph.onnx",
                           std::ios::out | std::ios::trunc | std::ios::binary);
  if (!model.SerializeToOstream(&model_file)) {
    std::cerr << "Unable to write model to file\n";
  }

  return 0;
}
