import ifj26.*

case class Point(x: Int, y: Int)

def mk(a: Int): Point = Point(a, a * 2)

@main def main(): Unit =
  val p = mk(3)
  val y = p.y
  print(y)
  print("\n")
