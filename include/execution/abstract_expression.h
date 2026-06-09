#ifndef LUMINADB_ABSTRACT_EXPRESSION_H
#define LUMINADB_ABSTRACT_EXPRESSION_H

#include "execution/abstract_executor.h"
#include "storage/tuple.hpp" // Added missing include

namespace luminadb { // Wrapped in namespace

enum class ExpressionType { CONSTANT, COLUMN_VALUE, COMPARISON };

class AbstractExpression {
public:
    AbstractExpression(ExpressionType type) : type_(type) {}
    virtual ~AbstractExpression() = default;

    // Evaluates the expression against a specific tuple slot
    virtual int32_t Evaluate(const Tuple *tuple) const = 0;

    inline ExpressionType GetType() const { return type_; }

private:
    ExpressionType type_;
};

} // namespace luminadb

#endif // LUMINADB_ABSTRACT_EXPRESSION_H