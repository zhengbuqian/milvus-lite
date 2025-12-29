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

#include "parser.h"
#include "milvus_plan_parser.h"
#include <stdexcept>

namespace milvus::local {

std::string
ParserToMessage(milvus::proto::schema::CollectionSchema& schema,
                const std::string& exprstr) {
    // Handle empty expression - return AlwaysTrueExpr
    if (exprstr.empty()) {
        milvus::proto::plan::AlwaysTrueExpr always_true_expr;
        milvus::proto::plan::Expr expr;
        expr.mutable_always_true_expr()->CopyFrom(always_true_expr);
        return expr.SerializeAsString();
    }

    // Serialize the schema to protobuf bytes
    std::string schema_bytes = schema.SerializeAsString();
    std::vector<uint8_t> schema_proto(schema_bytes.begin(), schema_bytes.end());

    // Register the schema with the plan parser
    auto handle = milvus::planparserv2::PlanParser::RegisterSchema(schema_proto);
    if (handle == milvus::planparserv2::kInvalidSchemaHandle) {
        throw std::runtime_error("Failed to register schema with plan parser");
    }

    try {
        // Parse the expression
        auto plan_bytes = milvus::planparserv2::PlanParser::Parse(handle, exprstr);

        // Unregister the schema
        auto err = milvus::planparserv2::PlanParser::UnregisterSchema(handle);
        if (!err.empty()) {
            // Log warning but don't fail - schema might be in use elsewhere
        }

        // Deserialize the PlanNode
        milvus::proto::plan::PlanNode plan_node;
        if (!plan_node.ParseFromArray(plan_bytes.data(), plan_bytes.size())) {
            throw std::runtime_error("Failed to parse PlanNode from plan parser output");
        }

        // Extract the Expr from PlanNode
        // The parser returns either query.predicates or predicates
        milvus::proto::plan::Expr expr;
        if (plan_node.has_query() && plan_node.query().has_predicates()) {
            expr.CopyFrom(plan_node.query().predicates());
        } else if (plan_node.has_predicates()) {
            expr.CopyFrom(plan_node.predicates());
        } else {
            // No predicates found, return AlwaysTrueExpr
            expr.mutable_always_true_expr();
        }

        return expr.SerializeAsString();
    } catch (const std::exception& e) {
        // Make sure to unregister schema on error
        milvus::planparserv2::PlanParser::UnregisterSchema(handle);
        throw;
    }
}

std::shared_ptr<milvus::proto::plan::Expr>
ParseIdentifier(const milvus::proto::schema::CollectionSchema& schema,
                const std::string& identifier) {
    // Create a mutable copy of the schema
    milvus::proto::schema::CollectionSchema mutable_schema = schema;

    auto result = std::make_shared<milvus::proto::plan::Expr>();
    std::string serialized = ParserToMessage(mutable_schema, identifier);
    if (!result->ParseFromString(serialized)) {
        throw std::runtime_error("Failed to parse expression from serialized data");
    }
    return result;
}

}  // namespace milvus::local
