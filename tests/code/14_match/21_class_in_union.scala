import ifj26.*

case class Point(x: Int, y: Int)

def describe(v: Int | Point): String =
  v match
    case n: Int => "int"
    case Point(a, b) => "point"
    case _ => "?"

@main def main(): Unit =
  val a = describe(5)
  val p = Point(1, 2)
  val b = describe(p)
  print(a)
  print(" ")
  print(b)
  print("\n")
