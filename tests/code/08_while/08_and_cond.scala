import ifj26.*

@main def main(): Unit =
  var i = 0
  while i < 10 && i * i < 20 do
    i = i + 1
  print(i)
  print("\n")
