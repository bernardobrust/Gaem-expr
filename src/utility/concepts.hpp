// Simple type enforcing
template<typename T>
concept SimpleType = std::is_trivial_v<T> && std::is_trivially_copyable_v<T>;
