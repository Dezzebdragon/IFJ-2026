import ifj26.*

def side(): Boolean =
  print("side\n")
  true

@main def main(): Unit =
  val a = false && side()
  print(a)
  print("\n")
  val b = true && side()
  print(b)
  print("\n")
