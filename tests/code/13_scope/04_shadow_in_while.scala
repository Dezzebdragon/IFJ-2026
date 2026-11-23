import ifj26.*

@main def main(): Unit =
  val x = 9
  var i = 0
  while i < 2 do
    val x = i
    print(x)
    i = i + 1
  print(x)
  print("\n")
