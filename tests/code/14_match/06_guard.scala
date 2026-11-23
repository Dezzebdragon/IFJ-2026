import ifj26.*

def sign(v: Int): String =
  v match
    case n: Int if n > 0 => "pos"
    case 0 => "zero"
    case _ => "neg"

@main def main(): Unit =
  val a = sign(5)
  val b = sign(0)
  val c = sign(-5)
  print(a)
  print(" ")
  print(b)
  print(" ")
  print(c)
  print("\n")
