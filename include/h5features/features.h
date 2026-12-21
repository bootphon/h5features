#ifndef H5FEATURES_FEATURES_H
#define H5FEATURES_FEATURES_H

#include <vector>

namespace h5features {
/**
   \brief The features class stores the features vectors of a `h5features::item`

   Each item's timestamp is associated to a features vector of constant
   dimension. Features are handled as float64 values, and stored on disk as
   float64 or float32 values, see `h5features::features::precision`.

 */
class features {
public:
  /**
     \brief The precision of the features once written on disk

     Features are read back as float64 whatever their precision. With
     `precision::float32` the values are rounded to float32 when written.
   */
  enum class precision { float64, float32 };

  // Lifecycle

  /// Destructor
  virtual ~features() = default;

  /// Copy constructor
  features(const features &) = default;

  /// Move constructor
  features(features &&) = default;

  /// Copy operator
  features &operator=(const features &) = default;

  /// Move operator
  features &operator=(features &&) = default;

  /// @name Constructors
  /// @{
  /**
     \brief Constructs a `features` instance from features vectors

     \param data A vector of `size * dim` scalars, with `size` frames of `dim`
     scalars each
     \param dim The dimension of each frame
     \param check When true, ensures the features are valid
     \param precision The precision of the features once written on disk

     \throw h5features::exception If `check` is true and the features are not valid

     \see h5features::features::validate

   */
  features(const std::vector<double> &data, std::size_t dim, bool check = true,
           precision precision = precision::float64);
  features(std::vector<double> &&data, std::size_t dim, bool check = true,
           precision precision = precision::float64);
  /// @}

  /// Returns true if the two `features` instances are equal
  bool operator==(const features &other) const noexcept;

  /// Returns true if the two `features` instances are not equal
  bool operator!=(const features &other) const noexcept;

  /// Returns the dimension of a features vector
  std::size_t dim() const;

  /// Returns the precision of the features once written on disk
  precision get_precision() const noexcept;

  /// Returns the number of features vectors
  std::size_t size() const noexcept;

  /**
     \brief Throws a `h5features::exception` if the features are not valid

     The features are valid if and only if:
     - it is non empty (at least one features vector)
     - all the vectors have the same dimension

     \throw h5features::exception If the features are not valid

   */
  void validate() const;

  /**
     \brief Returns the features data

     The returned `data` is such as `data[i * dim() + j]` the \f$j^{th}\f$
     dimension of the \f$i^{th}\f$ frame.

   */
  const std::vector<double> &data() const noexcept;

private:
  features() = delete;

  // The stored features
  std::vector<double> m_features;

  // The features dimension
  std::size_t m_dim;

  // The precision on disk
  precision m_precision;
};
} // namespace h5features

#endif // H5FEATURES_FEATURES_H
