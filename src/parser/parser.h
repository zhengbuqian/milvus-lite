// Copyright (C) 2019-2024 Zilliz. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License"); you may not
// use this file except in compliance with the License. You may obtain a copy of
// the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
// WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
// License for the specific language governing permissions and limitations under
// the License.

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "pb/plan.pb.h"
#include "pb/schema.pb.h"

namespace milvus::local {

/**
 * @brief Parse an expression string into a serialized Expr protobuf.
 *
 * This function uses the Go-based plan parser (plan-parser-so) to parse
 * the expression. The parser returns a PlanNode, from which we extract
 * the predicates (Expr).
 *
 * @param schema The collection schema.
 * @param exprstr The expression string to parse (e.g., "field > 10").
 * @return std::string The serialized Expr protobuf as a string.
 * @throws std::runtime_error if parsing fails.
 */
std::string
ParserToMessage(milvus::proto::schema::CollectionSchema& schema,
                const std::string& exprstr);

/**
 * @brief Parse an expression string and return the parsed Expr.
 *
 * @param helper The schema helper containing the schema.
 * @param identifier The expression string to parse.
 * @return std::shared_ptr<milvus::proto::plan::Expr> The parsed expression.
 */
std::shared_ptr<milvus::proto::plan::Expr>
ParseIdentifier(const milvus::proto::schema::CollectionSchema& schema,
                const std::string& identifier);

}  // namespace milvus::local
