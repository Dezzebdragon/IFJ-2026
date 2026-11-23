import ifj26.*

case class P(x: Int, y: Double)

def f(p: P | Int): Double =
  p match
    case P(a, b) => b + a
    case n: Int => n
    case _ => 0

@main
def main(): Unit =
  val ok = 0
