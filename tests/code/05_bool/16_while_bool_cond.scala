import ifj26.*

@main def main(): Unit =
  var go = true
  var n = 0
  while go do
    n = n + 1
    if n == 3 then
      go = false
  print(n)
  print("\n")
