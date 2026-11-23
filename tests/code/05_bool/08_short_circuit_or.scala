import ifj26.*

def side(): Boolean =
  print("side\n")
  true

@main def main(): Unit =
  val a = true || side()
  print(a)
  print("\n")
  val b = false || side()
  print(b)
  print("\n")
