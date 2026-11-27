#pragma once
#include "domain/Domain.h"
#include <functional>
namespace are {
class Repository {
  public:
    virtual ~Repository() = default;
    virtual Snapshot load() const = 0;
    virtual Result transact(const std::function<Result(Snapshot &)> &action) = 0;
};
class StorageConflict : public ValidationError {
  public:
    using ValidationError::ValidationError;
};
} // namespace are
