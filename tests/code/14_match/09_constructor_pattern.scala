import ifj26.*

case class Point(x: Int, y: Int)

@main def main(): Unit =
  val p = Point(3, 4)
  val r = p match
    case Point(a, b) => a + b
    case _ => 0
  print(r)
  print("\n")
