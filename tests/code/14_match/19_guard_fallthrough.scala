import ifj26.*

@main def main(): Unit =
  val v = -3
  val r = v match
    case n: Int if n > 0 => "pos"
    case n: Int if n < -2 => "very neg"
    case _ => "other"
  print(r)
  print("\n")
