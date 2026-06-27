#pragma once

namespace net {

class Fd {
 public:
  Fd() = default;
  explicit Fd(int fd);

  Fd(const Fd&) = delete;
  Fd& operator=(const Fd&) = delete;

  Fd(Fd&& other) noexcept;
  Fd& operator=(Fd&& other) noexcept;

  ~Fd();

  int get() const;
  explicit operator bool() const;

  void close();

 private:
  int fd_ = -1;
};

}  // namespace net
