#ifndef LUMINADB_COLUMN_VALUE_EXPRESSION_H
#define LUMINADB_COLUMN_VALUE_EXPRESSION_H

#include "execution/abstract_expression.h"
#include "storage/tuple.hpp" // FIX: Gives this file access to the layout of Tuple so it can resolve tuple->rid_

namespace luminadb {

class ColumnValueExpression : public AbstractExpression {
public:
    // Ensure ExpressionType::COLUMN_VALUE matches what's declared in abstract_expression.h
    ColumnValueExpression(uint32_t col_idx) 
        : AbstractExpression(ExpressionType::COLUMN_VALUE), col_idx_(col_idx) {}

    int32_t Evaluate(const Tuple *tuple) const override {
        if (col_idx_ == 0) {
            return tuple->rid_;
        }
        return 0;
    }

private:
    uint32_t col_idx_;
};

} // namespace luminadb

#endif // LUMINADB_COLUMN_VALUE_EXPRESSION_H