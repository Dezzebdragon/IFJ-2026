import ifj26.*

type Num = Int | Double

def f(v: Num): String =
  v match
    case i: Int => "int"
    case d: Double => "double"
    case _ => "?"

@main def main(): Unit =
  val a = f(1)
  val b = f(1.5)
  print(a)
  print(" ")
  print(b)
  print("\n")
