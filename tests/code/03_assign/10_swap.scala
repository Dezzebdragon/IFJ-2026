import ifj26.*

@main def main(): Unit =
  var a = 1
  var b = 2
  val tmp = a
  a = b
  b = tmp
  print(a)
  print(b)
  print("\n")
